import AccountContext
import AsyncDisplayKit
import AvatarNode
import Display
import Foundation
import PresentationDataUtils
import SwiftSignalKit
import TelegramCore
import TelegramPresentationData
import TelegramStringFormatting
import UIKit

private extension CodeGramInboxSource {
    init(_ context: AccountContext) {
        self.init(record: context.account.id.int64, user: context.account.peerId.toInt64(), test: context.account.testingEnvironment)
    }
}

public protocol CodeGramInboxHost: AnyObject {
    func selectCodeGramInbox(_ enabled: Bool)
}

public enum CodeGramInboxProfile {
    public static func isActive(_ context: AccountContext) -> Bool {
        return CodeGramInboxMode.active() == CodeGramInboxSource(context)
    }

    public static func select(_ context: AccountContext?) {
        CodeGramInboxMode.select(context.map { CodeGramInboxSource($0) })
    }

    public static func make(context: AccountContext, item: UITabBarItem) -> ViewController {
        let controller = CodeGramInboxController(context: context)
        controller.tabBarItem.title = item.title ?? "Чаты"
        controller.tabBarItem.image = item.image ?? UIImage(systemName: "bubble.left.and.bubble.right.fill")
        controller.tabBarItem.selectedImage = item.selectedImage
        return controller
    }
}

private struct InboxAccount {
    let context: AccountContext
    let peer: EnginePeer
    var source: CodeGramInboxSource { CodeGramInboxSource(self.context) }
}

private struct InboxChat {
    let key: CodeGramInboxKey
    let owner: InboxAccount
    let peer: EnginePeer
    let timestamp: Int32
    let preview: String
    let unread: Int
    let marked: Bool
}

private struct InboxBatch {
    let owner: InboxAccount
    let chats: [InboxChat]
}

// One combined engine view per account, including old and archived selections.
// A chat's row is never looked up in the currently selected account by peer alone.
private func inboxBatch(context: AccountContext, selection: CodeGramInboxSelection) -> Signal<InboxBatch?, NoError> {
    let source = CodeGramInboxSource(context)
    let ids = selection.peers(for: source).map { EnginePeer.Id($0) }
    return context.engine.data.subscribe(
        TelegramEngine.EngineData.Item.Peer.Peer(id: context.account.peerId),
        EngineDataList(ids.map { TelegramEngine.EngineData.Item.Peer.Peer(id: $0) }),
        EngineDataList(ids.map { TelegramEngine.EngineData.Item.Messages.TopMessage(id: $0) }),
        EngineDataList(ids.map { TelegramEngine.EngineData.Item.Messages.PeerUnreadState(id: $0) })
    )
    |> map { accountPeer, peers, messages, counters -> InboxBatch? in
        guard let accountPeer else { return nil }
        let owner = InboxAccount(context: context, peer: accountPeer)
        var chats: [InboxChat] = []
        for (index, id) in ids.enumerated() {
            guard let peer = peers[index], peer.id == id, id.namespace != Namespaces.Peer.SecretChat else { continue }
            let message = messages[index]
            let text = String((message?.text ?? "").prefix(180)).components(separatedBy: .newlines).joined(separator: " ")
            let preview = text.isEmpty ? (message == nil ? "Нет сообщений" : "Вложение или событие") : text
            let counter = counters[index]
            chats.append(InboxChat(key: CodeGramInboxKey(source: source, peer: id.toInt64()), owner: owner, peer: peer,
                                   timestamp: message?.timestamp ?? 0, preview: preview, unread: counter.count, marked: counter.isMarkedUnread))
        }
        return InboxBatch(owner: owner, chats: chats)
    }
}

private final class InboxPeerCell: CodeGramInboxCell {
    private let avatar = AvatarNode(font: .systemFont(ofSize: 21, weight: .medium))
    private let ownerAvatar = AvatarNode(font: .systemFont(ofSize: 9, weight: .medium))
    var chatKey: CodeGramInboxKey?
    var source: CodeGramInboxSource?

    override init(style: UITableViewCell.CellStyle, reuseIdentifier: String?) {
        super.init(style: style, reuseIdentifier: reuseIdentifier)
        self.avatar.frame = CGRect(x: 0, y: 0, width: 56, height: 56)
        self.ownerAvatar.frame = CGRect(x: 0, y: 0, width: 20, height: 20)
        self.avatarSlot.addSubview(self.avatar.view)
        self.ownerSlot.addSubview(self.ownerAvatar.view)
    }

    required init?(coder: NSCoder) {
        fatalError("init(coder:) is not supported")
    }

    func bind(owner: InboxAccount, chat: InboxChat?, ownerName: String, switching: Bool, count: Int, time: String, presentation: PresentationData) {
        let theme = presentation.theme
        self.chatKey = chat?.key
        self.source = owner.source
        self.avatar.setPeer(context: owner.context, theme: theme, peer: chat?.peer ?? owner.peer, displayDimensions: self.avatar.frame.size)
        let title: String
        if let chat {
            self.ownerAvatar.setPeer(context: owner.context, theme: theme, peer: owner.peer, displayDimensions: self.ownerAvatar.frame.size)
            title = chat.peer.id == owner.peer.id ? presentation.strings.DialogList_SavedMessages :
                chat.peer.displayTitle(strings: presentation.strings, displayOrder: presentation.nameDisplayOrder)
        } else {
            title = ownerName
        }
        self.display(name: title, preview: chat?.preview ?? (switching ? "Перейти в аккаунт" : count == 0 ? "Выбрать чаты и каналы" : "Выбрано · \(count)"),
                     owner: chat == nil ? nil : ownerName, time: time, unread: chat?.unread ?? 0, marked: chat?.marked ?? false,
                     accent: theme.list.itemAccentColor, foreground: theme.list.itemPrimaryTextColor,
                     secondary: theme.list.itemSecondaryTextColor, background: theme.list.plainBackgroundColor)
    }
}

final class CodeGramInboxController: ViewController, UITableViewDelegate, UITableViewDataSource, UISearchBarDelegate {
    private let searchBar = UISearchBar()
    private var visibleChats: [InboxChat] = []
    private var switchingProfile = false
    private let primarySource: CodeGramInboxSource
    private let shared: SharedAccountContext
    private let table = UITableView(frame: .zero, style: .plain)
    private let subscriptions = DisposableSet()
    private let batches = MetaDisposable()
    private let pickerResult = MetaDisposable()
    private var sessions: [CodeGramInboxSource: Disposable] = [:]
    private var active: [AccountContext] = []
    private var owners: [InboxAccount] = []
    private var chats: [InboxChat] = []
    private var selection = CodeGramInboxSelection.load()
    private var choosing = false
    private var foreground = false
    private var pickerSource: CodeGramInboxSource?
    private var presentation: PresentationData
    private var generation = 0
    private let clock = DateFormatter()
    private let day = DateFormatter()

    init(context: AccountContext) {
        self.primarySource = CodeGramInboxSource(context)
        self.shared = context.sharedContext
        self.presentation = context.sharedContext.currentPresentationData.with { $0 }
        super.init(navigationBarPresentationData: NavigationBarPresentationData(presentationData: self.presentation))
        self.title = "Общие чаты"
        self.navigationItem.leftBarButtonItem = UIBarButtonItem(image: UIImage(systemName: "person.2.circle"), style: .plain, target: self, action: #selector(self.showProfiles))
        self.navigationItem.leftBarButtonItem?.accessibilityLabel = "Аккаунты"
        self.statusBar.statusBarStyle = self.presentation.theme.rootController.statusBarStyle.style
        self.clock.dateFormat = "HH:mm"
        self.day.dateFormat = "dd.MM"
    }

    required init(coder: NSCoder) {
        fatalError("init(coder:) is not supported")
    }

    deinit {
        self.subscriptions.dispose()
        self.batches.dispose()
        self.pickerResult.dispose()
        for token in self.sessions.values { token.dispose() }
    }

    override func loadDisplayNode() {
        self.displayNode = ASDisplayNode()
        self.table.contentInsetAdjustmentBehavior = .never
        self.searchBar.placeholder = "Поиск по чатам и аккаунтам"
        self.searchBar.searchBarStyle = .minimal
        self.searchBar.delegate = self
        self.searchBar.sizeToFit()
        self.table.keyboardDismissMode = .onDrag
        self.table.dataSource = self
        self.table.delegate = self
        self.table.register(InboxPeerCell.self, forCellReuseIdentifier: "inbox")
        self.displayNode.view.addSubview(self.table)
        self.displayNodeDidLoad()
        self.subscriptions.add((self.shared.presentationData |> deliverOnMainQueue).start(next: { [weak self] data in
            guard let self else { return }
            self.presentation = data
            self.statusBar.statusBarStyle = data.theme.rootController.statusBarStyle.style
            self.navigationBar?.updatePresentationData(NavigationBarPresentationData(presentationData: data), transition: .immediate)
            self.table.overrideUserInterfaceStyle = data.theme.overallDarkAppearance ? .dark : .light
            self.table.backgroundColor = data.theme.list.plainBackgroundColor
            self.displayNode.backgroundColor = data.theme.list.plainBackgroundColor
            self.table.reloadData()
        }))
        self.subscriptions.add((self.shared.applicationBindings.applicationInForeground |> deliverOnMainQueue).start(next: { [weak self] value in
            self?.foreground = value
            self?.updateSessions()
        }))
        self.subscriptions.add((self.shared.activeAccountContexts |> deliverOnMainQueue).start(next: { [weak self] _, accounts, _ in
            guard let self else { return }
            self.active = accounts.map { $0.1 }
            self.owners.removeAll { owner in !accounts.contains(where: { $0.1 === owner.context }) }
            self.chats.removeAll { chat in !accounts.contains(where: { $0.1 === chat.owner.context }) }
            self.refresh()
            self.observeSelection()
        }))
    }

    override func containerLayoutUpdated(_ layout: ContainerViewLayout, transition: ContainedViewLayoutTransition) {
        super.containerLayoutUpdated(layout, transition: transition)
        self.table.frame = CGRect(origin: .zero, size: layout.size)
        self.table.contentInset = UIEdgeInsets(top: self.cleanNavigationHeight, left: layout.safeInsets.left,
                                              bottom: layout.insets(options: .input).bottom + 12, right: layout.safeInsets.right)
        self.table.verticalScrollIndicatorInsets = self.table.contentInset
    }

    override func viewWillAppear(_ animated: Bool) {
        super.viewWillAppear(animated)
        self.pickerSource = nil
        self.updateSessions()
        self.table.reloadData()
    }

    // Keep source sessions connected while this stack is in use, including a
    // pushed conversation. Do not change the app's primary account or presence.
    private func updateSessions() {
        var needed = Set(self.selection.keys.map { $0.source })
        if let pickerSource = self.pickerSource { needed.insert(pickerSource) }
        needed.formIntersection(self.active.map { CodeGramInboxSource($0) })
        if !self.foreground { needed.removeAll() }
        for source in Array(self.sessions.keys) where !needed.contains(source) {
            self.sessions.removeValue(forKey: source)?.dispose()
        }
        for context in self.active {
            let source = CodeGramInboxSource(context)
            if needed.contains(source), self.sessions[source] == nil {
                self.sessions[source] = self.shared.setAccountUserInterfaceInUse(context.account.id)
            }
        }
    }

    private func observeSelection() {
        self.updateSessions()
        self.generation += 1
        let generation = self.generation
        let signals = self.active.map { inboxBatch(context: $0, selection: self.selection) }
        guard !signals.isEmpty else {
            self.batches.set(nil)
            return
        }
        self.batches.set((combineLatest(signals) |> deliverOnMainQueue).start(next: { [weak self] values in
            guard let self, self.generation == generation else { return }
            let batches = values.compactMap { $0 }
            self.owners = batches.map { $0.owner }
            self.chats = batches.flatMap { $0.chats }.sorted { a, b in
                if a.timestamp != b.timestamp { return a.timestamp > b.timestamp }
                if a.key.source.record != b.key.source.record { return a.key.source.record < b.key.source.record }
                return a.key.peer < b.key.peer
            }
            self.refresh()
        }))
    }

    private var showingAccounts: Bool { self.switchingProfile || self.choosing || self.chats.isEmpty }

    @objc private func showProfiles() {
        self.switchingProfile.toggle()
        self.choosing = false
        self.refresh()
        self.table.setContentOffset(CGPoint(x: 0, y: -self.table.contentInset.top), animated: false)
    }

    func searchBar(_ searchBar: UISearchBar, textDidChange searchText: String) {
        self.refresh()
    }

    func searchBarSearchButtonClicked(_ searchBar: UISearchBar) {
        searchBar.resignFirstResponder()
    }

    private func refresh() {
        self.title = self.switchingProfile ? "Аккаунты" : "Общие чаты"
        let unread = self.chats.filter { $0.unread > 0 || $0.marked }.count
        self.tabBarItem.badgeValue = unread == 0 ? nil : String(unread)
        if self.showingAccounts {
            self.searchBar.resignFirstResponder()
            self.searchBar.text = nil
            self.table.tableHeaderView = nil
        } else if self.table.tableHeaderView == nil {
            self.table.tableHeaderView = self.searchBar
        }
        let query = (self.searchBar.text ?? "").trimmingCharacters(in: .whitespacesAndNewlines)
        self.visibleChats = query.isEmpty ? self.chats : self.chats.filter { chat in
            let name = chat.peer.id == chat.owner.peer.id ? self.presentation.strings.DialogList_SavedMessages :
                chat.peer.displayTitle(strings: self.presentation.strings, displayOrder: self.presentation.nameDisplayOrder)
            return name.localizedCaseInsensitiveContains(query) || self.label(for: chat.owner).localizedCaseInsensitiveContains(query)
        }
        let title = self.showingAccounts ? "Готово" : "Выбрать"
        if self.chats.isEmpty && !self.switchingProfile {
            self.navigationItem.rightBarButtonItem = nil
        } else if self.navigationItem.rightBarButtonItem?.title != title {
            self.navigationItem.rightBarButtonItem = UIBarButtonItem(title: title, style: .plain, target: self, action: #selector(self.changeMode))
        }
        self.table.rowHeight = self.showingAccounts ? 76 : 88
        self.table.reloadData()
    }

    @objc private func changeMode() {
        self.choosing = !self.showingAccounts
        self.switchingProfile = false
        self.refresh()
        self.table.setContentOffset(CGPoint(x: 0, y: -self.table.contentInset.top), animated: false)
    }

    private func label(for owner: InboxAccount) -> String {
        let name = owner.peer.displayTitle(strings: self.presentation.strings, displayOrder: self.presentation.nameDisplayOrder)
        let duplicate = self.owners.contains { other in
            other.source != owner.source && other.peer.displayTitle(strings: self.presentation.strings, displayOrder: self.presentation.nameDisplayOrder) == name
        }
        if duplicate || name.isEmpty {
            let handle = owner.peer.addressName.map { "@" + $0 } ?? String(owner.source.user)
            return name.isEmpty ? handle : name + " · " + handle
        }
        return name
    }

    func tableView(_ tableView: UITableView, titleForFooterInSection section: Int) -> String? {
        if self.switchingProfile { return "Выберите аккаунт, чтобы открыть его обычный список чатов." }
        if !self.showingAccounts && self.visibleChats.isEmpty { return "Чаты не найдены" }
        guard self.showingAccounts, !self.owners.isEmpty else { return nil }
        return "Выберите аккаунт и отметьте чаты и каналы. Для каждого чата будет использоваться указанный рядом аккаунт."
    }

    func tableView(_ tableView: UITableView, numberOfRowsInSection section: Int) -> Int {
        return self.showingAccounts ? self.owners.count : self.visibleChats.count
    }

    func tableView(_ tableView: UITableView, cellForRowAt indexPath: IndexPath) -> UITableViewCell {
        let cell = tableView.dequeueReusableCell(withIdentifier: "inbox", for: indexPath) as! InboxPeerCell
        let chat = self.showingAccounts ? nil : self.visibleChats[indexPath.row]
        let owner = chat?.owner ?? self.owners[indexPath.row]
        var time = ""
        if let chat, chat.timestamp > 0 {
            let date = Date(timeIntervalSince1970: TimeInterval(chat.timestamp))
            time = (Calendar.current.isDateInToday(date) ? self.clock : self.day).string(from: date)
        }
        cell.bind(owner: owner, chat: chat, ownerName: self.label(for: owner), switching: self.switchingProfile,
                  count: chat == nil ? self.selection.peers(for: owner.source).count : 0, time: time, presentation: self.presentation)
        return cell
    }

    func tableView(_ tableView: UITableView, didSelectRowAt indexPath: IndexPath) {
        tableView.deselectRow(at: indexPath, animated: true)
        guard let cell = tableView.cellForRow(at: indexPath) as? InboxPeerCell, let source = cell.source,
              let owner = self.owners.first(where: { $0.source == source }),
              self.active.contains(where: { $0 === owner.context }) else { return }
        self.searchBar.resignFirstResponder()
        if self.switchingProfile {
            if source == self.primarySource {
                (self.shared.mainWindow?.viewController as? CodeGramInboxHost)?.selectCodeGramInbox(false)
            } else {
                CodeGramInboxProfile.select(nil)
                self.shared.switchToAccount(id: owner.context.account.id, fromSettingsController: nil, withChatListController: nil)
            }
        } else if self.showingAccounts {
            self.chooseChats(owner: owner)
        } else if let key = cell.chatKey, key.source == source, self.selection.keys.contains(key),
                  let chat = self.chats.first(where: { $0.key == key }),
                  let navigation = self.shared.mainWindow?.viewController as? NavigationController {
            self.navigationItem.backBarButtonItem = UIBarButtonItem(title: self.label(for: owner), style: .plain, target: nil, action: nil)
            self.shared.navigateToChatController(NavigateToChatControllerParams(
                navigationController: navigation, context: owner.context, chatLocation: .peer(chat.peer),
                keepStack: .always, useExisting: false, showsUnreadChatsBackBadge: false
            ))
        }
    }

    private func chooseChats(owner: InboxAccount) {
        let source = owner.source
        self.pickerSource = source
        self.updateSessions()
        let ids = Set(self.selection.peers(for: source).map { EnginePeer.Id($0) })
        let mode = ContactMultiselectionControllerMode.ChatSelection(
            title: self.label(for: owner), searchPlaceholder: "Поиск чатов и каналов", selectedChats: ids,
            additionalCategories: nil, chatListFilters: nil
        )
        let picker = self.shared.makeContactMultiselectionController(ContactMultiselectionControllerParams(
            context: owner.context, mode: .chatSelection(mode), filters: [], onlyWriteable: false, alwaysEnabled: true
        ))
        picker.navigationPresentation = .modal
        self.pickerResult.set((picker.result |> take(1) |> deliverOnMainQueue).start(next: { [weak self, weak picker] result in
            guard let self, case let .result(peerIds, _) = result else { return }
            picker?.dismiss()
            guard self.active.contains(where: { CodeGramInboxSource($0) == source }) else { return }
            let values = peerIds.compactMap { item -> Int64? in
                guard case let .peer(id) = item, id.namespace != Namespaces.Peer.SecretChat else { return nil }
                return id.toInt64()
            }
            self.selection.replace(source, with: values)
            self.selection.save()
            self.choosing = false
            self.observeSelection()
        }))
        (self.shared.mainWindow?.viewController as? NavigationController)?.pushViewController(picker, animated: true)
    }

    func tableView(_ tableView: UITableView, trailingSwipeActionsConfigurationForRowAt indexPath: IndexPath) -> UISwipeActionsConfiguration? {
        guard !self.showingAccounts, self.visibleChats.indices.contains(indexPath.row) else { return nil }
        let key = self.visibleChats[indexPath.row].key
        let remove = UIContextualAction(style: .normal, title: "Убрать") { [weak self] _, _, done in
            guard let self else { done(false); return }
            self.selection.remove(key)
            self.selection.save()
            done(true)
            self.observeSelection()
        }
        remove.backgroundColor = .systemOrange
        let actions = UISwipeActionsConfiguration(actions: [remove])
        actions.performsFirstActionWithFullSwipe = false
        return actions
    }
}
