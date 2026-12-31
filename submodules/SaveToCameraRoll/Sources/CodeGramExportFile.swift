import Foundation

/// Owns only an export copy, never the MediaBox resource. Copying runs on the
/// caller's worker queue; unlinking always runs on a utility queue.
public final class CodeGramExportFile {
    public let url: URL
    private let lock = NSLock()
    private var directory: URL?

    public init?(sourcePath: String, fileName: String) {
        guard !fileName.isEmpty, fileName != ".", fileName != "..",
            (fileName as NSString).lastPathComponent == fileName,
            !fileName.contains("\0"), fileName.utf8.count <= 200 else { return nil }
        let directory = FileManager.default.temporaryDirectory.appendingPathComponent("codegram-media-export-" + UUID().uuidString, isDirectory: true)
        let url = directory.appendingPathComponent(fileName)
        do {
            try FileManager.default.createDirectory(at: directory, withIntermediateDirectories: false, attributes: [.posixPermissions: 0o700])
            try FileManager.default.copyItem(at: URL(fileURLWithPath: sourcePath).resolvingSymlinksInPath(), to: url)
        } catch {
            try? FileManager.default.removeItem(at: directory)
            return nil
        }
        self.directory = directory
        self.url = url
    }

    public func dispose() {
        self.lock.lock()
        let directory = self.directory
        self.directory = nil
        self.lock.unlock()
        guard let directory else { return }
        DispatchQueue.global(qos: .utility).async {
            try? FileManager.default.removeItem(at: directory)
        }
    }

    deinit { self.dispose() }
}

public enum CodeGramMediaExportFailure: Error {
    case emptyResource
    case copyFailed
    case downloadFailed
    case timedOut

    public var explanation: String {
        switch self {
        case .emptyResource:
            return "Файл фотографии ещё не получен или уже недоступен. Откройте фотографию полностью и повторите сохранение."
        case .copyFailed:
            return "Не удалось создать копию полученного файла. Проверьте свободное место на устройстве."
        case .downloadFailed:
            return "Не удалось получить оригинал фотографии. Файл может быть недоступен на сервере. Уже открытое изображение и доступность оригинала для загрузки могут различаться."
        case .timedOut:
            return "Загрузка оригинала не завершилась за 60 секунд. Проверьте подключение и повторите сохранение."
        }
    }
}

/// One result per export. Snapshot resource bytes before releasing their
/// observation, and ignore late fetch errors after a local copy has succeeded.
public final class CodeGramMediaExportPreparation {
    private let lock = NSLock()
    private var finished = false
    private let completion: (Result<CodeGramExportFile, CodeGramMediaExportFailure>) -> Void

    public init(completion: @escaping (Result<CodeGramExportFile, CodeGramMediaExportFailure>) -> Void) {
        self.completion = completion
    }

    /// The caller invokes this on a worker queue while holding the resource.
    public func snapshot(path: String, fileName: String) {
        self.lock.lock()
        guard !self.finished else {
            self.lock.unlock()
            return
        }
        let result: Result<CodeGramExportFile, CodeGramMediaExportFailure>
        if let attributes = try? FileManager.default.attributesOfItem(atPath: URL(fileURLWithPath: path).resolvingSymlinksInPath().path),
           let size = attributes[.size] as? NSNumber, size.int64Value > 0 {
            if let file = CodeGramExportFile(sourcePath: path, fileName: fileName) {
                result = .success(file)
            } else {
                result = .failure(.copyFailed)
            }
        } else {
            result = .failure(.emptyResource)
        }
        self.finished = true
        self.lock.unlock()
        self.completion(result)
    }

    public func fail(_ error: CodeGramMediaExportFailure) {
        self.lock.lock()
        guard !self.finished else {
            self.lock.unlock()
            return
        }
        self.finished = true
        self.lock.unlock()
        self.completion(.failure(error))
    }

    public func cancel() {
        self.lock.lock()
        self.finished = true
        self.lock.unlock()
    }
}
