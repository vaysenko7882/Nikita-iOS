import Foundation
import UIKit
import UniformTypeIdentifiers
import Photos
import SwiftSignalKit
import TelegramCore
import AccountContext
import Display

/// Export the received bytes through the system sheet (Photos or Files), with
/// no playback/consumption side effect and no re-encoding on the main thread.
public func exportCodeGramDisappearingMedia(context: AccountContext, message: EngineMessage,
    sourceView: UIView, failed: @escaping () -> Void) {
    guard let media = message._asMessage().effectiveMedia.first(where: { $0 is TelegramMediaImage || $0 is TelegramMediaFile }) else {
        codeGramExportResult(context: context, message: "В этом сообщении не найден файл для сохранения.")
        return
    }
    let name: String
    let resource: TelegramMediaResource
    let contentType: MediaResourceUserContentType
    if let file = media as? TelegramMediaFile {
        resource = file.resource
        contentType = MediaResourceUserContentType(file: file)
        let fallback = "media." + (UTType(mimeType: file.mimeType)?.preferredFilenameExtension ?? "bin")
        let candidate = ((file.fileName ?? fallback) as NSString).lastPathComponent
        name = candidate.isEmpty || candidate == "." || candidate == ".." || candidate.utf8.count > 200 || candidate.contains("\0") ? fallback : candidate
    } else if let image = media as? TelegramMediaImage, let representation = largestImageRepresentation(image.representations) {
        resource = representation.resource
        contentType = .image
        name = "photo.jpg"
    } else {
        codeGramExportResult(context: context, message: "В сообщении отсутствует ссылка на оригинал фотографии.")
        return
    }
    let reference = AnyMediaReference.message(message: MessageReference(message._asMessage()), media: media)
    let id = EngineMediaResource.Id(resource.id)
    let worker = Queue(name: "org.codegram.media-export")
    let preparation = Signal<CodeGramExportFile, CodeGramMediaExportFailure> { subscriber in
        let observation = MetaDisposable()
        let fetch = MetaDisposable()
        let cancelled = Atomic(value: false)
        let state = CodeGramMediaExportPreparation { result in
            switch result {
            case let .success(file):
                subscriber.putNext(file)
                subscriber.putCompletion()
            case let .failure(error):
                subscriber.putError(error)
            }
        }
        worker.async {
            guard !cancelled.with({ $0 }) else { return }
            // Read the complete local original before starting any request that
            // can fail or revalidate an expiring message reference.
            if let path = context.engine.resources.completedResourcePath(id: id) {
                state.snapshot(path: path, fileName: name)
                return
            }
            observation.set((context.engine.resources.data(resource: EngineMediaResource(resource),
                waitUntilFetchStatus: false, attemptSynchronously: true)
            |> deliverOn(worker)).start(next: { data in
                guard data.isComplete else { return }
                // Copy in this callback, before disposing the source signal.
                state.snapshot(path: data.path, fileName: name)
            }))
            fetch.set((context.engine.resources.fetch(reference: reference.resourceReference(resource),
                userLocation: .peer(message.id.peerId), userContentType: contentType, reportResultStatus: true)
            |> deliverOn(worker)).start(error: { _ in
                // The observer and fetch may finish together. A local completed
                // resource wins over a late network/reference failure.
                if let path = context.engine.resources.completedResourcePath(id: id) {
                    state.snapshot(path: path, fileName: name)
                } else {
                    state.fail(.downloadFailed)
                }
            }))
        }
        return ActionDisposable {
            let _ = cancelled.swap(true)
            state.cancel()
            observation.dispose()
            fetch.dispose()
        }
    }
    let _ = (preparation
    |> timeout(60.0, queue: .mainQueue(), alternate: .fail(.timedOut))
    |> deliverOnMainQueue).startStandalone(next: { file in
        presentCodeGramExportDestinations(context: context, file: file, sourceView: sourceView, failed: failed)
    }, error: { error in
        codeGramExportResult(context: context, message: error.explanation)
    })
}

private func codeGramExportResult(context: AccountContext, message: String) {
    let alert = CodeGramPlainAlertController(title: nil, message: message, preferredStyle: .alert)
    alert.addAction(CodeGramPlainAlertAction(title: "ОК", style: .default))
    context.sharedContext.applicationBindings.presentNativeController(alert)
}

private func presentCodeGramExportDestinations(context: AccountContext, file: CodeGramExportFile,
    sourceView: UIView, failed: @escaping () -> Void) {
    let sheet = CodeGramPlainAlertController(title: "Сохранить оригинал", message: nil, preferredStyle: .actionSheet)
    sheet.addAction(CodeGramPlainAlertAction(title: "В галерею", style: .default, handler: { [weak sheet] _ in
        codeGramDismissMediaActions(sheet, perform: {
            PHPhotoLibrary.requestAuthorization(for: .addOnly) { status in
                guard status == .authorized || status == .limited else {
                    DispatchQueue.main.async {
                        codeGramExportResult(context: context, message: "Разрешите CodeGram добавлять фотографии в настройках iOS.")
                    }
                    return
                }
                PHPhotoLibrary.shared().performChanges({
                    let request = PHAssetCreationRequest.forAsset()
                    let type: PHAssetResourceType = UTType(filenameExtension: file.url.pathExtension)?.conforms(to: .movie) == true ? .video : .photo
                    request.addResource(with: type, fileURL: file.url, options: nil)
                }, completionHandler: { success, _ in
                    file.dispose()
                    DispatchQueue.main.async {
                        if success { codeGramExportResult(context: context, message: "Сохранено в галерею") } else { failed() }
                    }
                })
            }
        })
    }))
    sheet.addAction(CodeGramPlainAlertAction(title: "В Избранное оригиналом", style: .default, handler: { [weak sheet] _ in
        codeGramDismissMediaActions(sheet, perform: {
            DispatchQueue.global(qos: .utility).async {
                guard let data = try? Data(contentsOf: file.url), !data.isEmpty else {
                    DispatchQueue.main.async(execute: failed)
                    return
                }
                let resourceId = Int64.random(in: 1 ... Int64.max)
                let resource = LocalFileMediaResource(fileId: resourceId, size: Int64(data.count))
                context.engine.resources.storeResourceData(id: EngineMediaResource.Id(resource.id), data: data, synchronous: true)
                let media = TelegramMediaFile(fileId: EngineMedia.Id(namespace: Namespaces.Media.LocalFile, id: resourceId),
                    partialReference: nil, resource: resource, previewRepresentations: [], videoThumbnails: [],
                    immediateThumbnailData: nil, mimeType: UTType(filenameExtension: file.url.pathExtension)?.preferredMIMEType ?? "application/octet-stream",
                    size: Int64(data.count), attributes: [.FileName(fileName: file.url.lastPathComponent)], alternativeRepresentations: [])
                let _ = (context.engine.messages.enqueueOutgoingMessage(to: context.account.peerId, replyTo: nil, content: .file(.standalone(media: media)))
                |> deliverOnMainQueue).startStandalone(next: { ids in
                    file.dispose()
                    if ids.contains(where: { $0 != nil }) {
                        codeGramExportResult(context: context, message: "Оригинал добавлен в очередь отправки в Избранное")
                    } else { failed() }
                })
            }
        })
    }))
    sheet.addAction(CodeGramPlainAlertAction(title: "Поделиться / Сохранить в Файлы", style: .default, handler: { [weak sheet] _ in
        codeGramDismissMediaActions(sheet, perform: {
            let controller = UIActivityViewController(activityItems: [file.url], applicationActivities: nil)
            let anchor = codeGramMediaPopoverAnchor(in: sourceView)
            controller.popoverPresentationController?.sourceView = anchor
            controller.popoverPresentationController?.sourceRect = anchor.bounds
            controller.completionWithItemsHandler = { _, _, _, _ in file.dispose() }
            context.sharedContext.applicationBindings.presentNativeController(controller)
        })
    }))
    sheet.addAction(CodeGramPlainAlertAction(title: "Отмена", style: .cancel))
    context.sharedContext.applicationBindings.presentNativeController(sheet)
}
