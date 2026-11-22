import UIKit
import Display
import AccountContext
import TelegramCore
import TelegramPresentationData
import SwiftSignalKit
import UndoUI
import PromptUI

struct ProfileGiftVisibilityStrings {
    let russian: Bool

    init(languageCode: String) {
        self.russian = languageCode.lowercased().hasPrefix("ru")
    }

    func text(_ russian: String, _ english: String) -> String {
        return self.russian ? russian : english
    }

    func title(visible: Bool) -> String {
        return visible ? self.text("Показать все подарки", "Show All Gifts") : self.text("Скрыть все подарки", "Hide All Gifts")
    }

    func changed(_ count: Int, visible: Bool) -> String {
        return visible ? self.text("Показано подарков: \(count).", "Gifts shown: \(count).") : self.text("Скрыто подарков: \(count).", "Gifts hidden: \(count).")
    }
}

/// Kept alive independently of the profile pane. A second batch for the same
/// account cannot overtake an outstanding saveStarGift request, even on cancel.
final class ProfileGiftVisibilityController {
    private static var active: [ObjectIdentifier: ProfileGiftVisibilityController] = [:]

    private let context: AccountContext
    private let gifts: ProfileGiftsContext
    private let collections: ProfileGiftsCollectionsContext
    private weak var parent: ViewController?
    private let visible: Bool
    private let strings: ProfileGiftVisibilityStrings
    private let presentationData: PresentationData
    private let cancel = ValuePromise(false, ignoreRepeated: true)
    private let disposable = MetaDisposable()
    private var alert: AlertController?
    private var updateProgress: ((Int64, Int64) -> Void)?

    static func start(context: AccountContext, gifts: ProfileGiftsContext, collections: ProfileGiftsCollectionsContext, parent: ViewController?, visible: Bool) {
        guard let parent else { return }
        let key = ObjectIdentifier(context.account)
        guard self.active[key] == nil else {
            let languageCode = context.sharedContext.currentPresentationData.with { $0 }.strings.baseLanguageCode
            context.sharedContext.applicationBindings.displayNotification(ProfileGiftVisibilityStrings(languageCode: languageCode).text("Дождитесь завершения текущей операции с подарками.", "Wait for the current gift operation to finish."))
            return
        }
        let operation = ProfileGiftVisibilityController(context: context, gifts: gifts, collections: collections, parent: parent, visible: visible)
        self.active[key] = operation
        operation.start()
    }

    private init(context: AccountContext, gifts: ProfileGiftsContext, collections: ProfileGiftsCollectionsContext, parent: ViewController?, visible: Bool) {
        self.context = context
        self.gifts = gifts
        self.collections = collections
        self.parent = parent
        self.visible = visible
        self.presentationData = context.sharedContext.currentPresentationData.with { $0 }
        self.strings = ProfileGiftVisibilityStrings(languageCode: self.presentationData.strings.baseLanguageCode)
    }

    deinit {
        self.disposable.dispose()
    }

    private func start() {
        guard let parent = self.parent else {
            Self.active.removeValue(forKey: ObjectIdentifier(self.context.account))
            return
        }
        let strings = self.strings
        let (alert, updateProgress) = progressAlertController(sharedContext: self.context.sharedContext, title: strings.title(visible: self.visible), text: strings.text("Загружаем список подарков…", "Loading your gifts…"), progressText: { current, total in
            strings.text("Обработано: \(current) из \(total)", "Processed: \(current) of \(total)")
        }, cancel: { [weak self] in
            self?.cancel.set(true)
        })
        let dismissed = alert.dismissed
        alert.dismissed = { [weak self] outside in
            dismissed?(outside)
            self?.cancel.set(true)
        }
        self.alert = alert
        self.updateProgress = updateProgress
        parent.present(alert, in: .window(.root))
        self.disposable.set((self.context.engine.payments.setAllProfileGiftsVisible(self.visible, cancel: self.cancel.get() |> filter { $0 } |> map { _ in () })
        |> deliverOnMainQueue).start(next: { [weak self] progress in
            self?.update(progress)
        }))
    }

    private func update(_ progress: ProfileGiftVisibilityProgress) {
        switch progress {
        case .loading:
            break
        case let .updating(changed, total):
            self.updateProgress?(Int64(changed), Int64(total))
        case let .completed(changed, unavailable):
            var text: String
            if changed == 0 && unavailable == 0 {
                text = self.visible ? self.strings.text("Все подарки уже показаны в профиле.", "All gifts are already shown on your profile.") : self.strings.text("Все подарки уже скрыты из профиля.", "All gifts are already hidden from your profile.")
            } else {
                text = self.strings.changed(changed, visible: self.visible)
            }
            if unavailable != 0 {
                text += self.strings.text(" Не удалось изменить подарков: \(unavailable). Обновите список и повторите попытку.", "Gifts that could not be changed: \(unavailable). Refresh the list and try again.")
            }
            self.finish(text: text)
        case let .cancelled(changed, _):
            self.finish(text: self.strings.text("Операция отменена. ", "Cancelled. ") + self.strings.changed(changed, visible: self.visible))
        case let .failed(changed, _, reason):
            var text = self.strings.changed(changed, visible: self.visible) + " "
            switch reason {
            case let .floodWait(seconds):
                text += self.strings.text("Telegram ограничил частоту запросов. Повторите через \(seconds) сек.", "Telegram limited the request rate. Try again in \(seconds) seconds.")
            case .network:
                text += self.strings.text("Не удалось завершить операцию. Проверьте подключение и повторите попытку.", "Could not finish. Check your connection and try again.")
            case .incompleteList:
                text += self.strings.text("Не удалось загрузить полный список подарков. Повторите попытку.", "Could not load the complete gift list. Please try again.")
            }
            self.finish(text: text)
        }
    }

    private func finish(text: String) {
        // The strong gifts property keeps the collections context's weak root
        // alive until it and all opened collections have refreshed server state.
        self.collections.reloadGiftContexts()
        self.disposable.dispose()
        let alert = self.alert
        self.alert = nil
        self.updateProgress = nil
        let showResult = { [self] in
            if let parent = self.parent {
                parent.present(UndoOverlayController(presentationData: self.presentationData, content: .info(title: nil, text: text, timeout: 6.0, customUndoText: nil), elevatedLayout: true, animateInAsReplacement: false, action: { _ in return false }), in: .window(.root))
            } else {
                self.context.sharedContext.applicationBindings.displayNotification(text)
            }
        }
        if let alert, alert.presentingViewController != nil {
            alert.dismiss(completion: showResult)
        } else {
            showResult()
        }
        Self.active.removeValue(forKey: ObjectIdentifier(self.context.account))
    }
}
