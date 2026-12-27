import UIKit

private final class InboxFixture: UIViewController {
    private var cells: [CodeGramInboxCell] = []
    private var started = false

    override func viewDidAppear(_ animated: Bool) {
        super.viewDidAppear(animated)
        guard !self.started else { return }
        self.started = true
        self.view.backgroundColor = .systemBackground
        for _ in 0 ..< 5 {
            let cell = CodeGramInboxCell(style: .default, reuseIdentifier: nil)
            cell.avatarSlot.layer.cornerRadius = 28
            cell.ownerSlot.layer.cornerRadius = 10
            self.view.addSubview(cell)
            self.cells.append(cell)
        }
        self.render(0)
    }

    private func render(_ step: Int) {
        let phase = ["chats-light", "accounts-light", "accounts-dark", "chats-dark"][step]
        let accounts = step == 1 || step == 2
        let width = step == 3 ? 320.0 : self.view.bounds.width
        let names = ["Работа", "Дом", "Друзья", "Проекты", "Длинное имя для проверки вёрстки и обрезки"]
        let chats = ["Городские новости", "Городские новости", "Саша", "Дизайн", "Новый канал с очень длинным названием"]
        let colors: [UIColor] = [.systemIndigo, .systemOrange, .systemMint, .systemRed, .systemPurple]
        let height: CGFloat = accounts ? 76 : 88
        self.overrideUserInterfaceStyle = step < 2 ? .light : .dark
        for (i, cell) in self.cells.enumerated() {
            cell.frame = CGRect(x: 0, y: self.view.safeAreaInsets.top + 10 + CGFloat(i) * height, width: width, height: height)
            cell.avatarSlot.backgroundColor = accounts ? colors[i] : (i < 2 ? .systemTeal : .systemGray4)
            cell.ownerSlot.backgroundColor = colors[i]
            cell.display(name: accounts ? names[i] : chats[i], preview: accounts ? "Выбрано · 2" : "Обсудим завтра на встрече, хорошо?",
                         owner: accounts ? nil : names[i], time: accounts ? "" : "09:41", unread: accounts ? 0 : [10, 0, 0, 2, 1001][i],
                         marked: !accounts && i == 2, accent: .systemBlue, foreground: .label, secondary: .secondaryLabel, background: .systemBackground)
            cell.layoutIfNeeded()
            precondition(!cell.nameLabel.frame.intersects(cell.timeLabel.frame))
            precondition(cell.avatarSlot.frame.maxX < cell.nameLabel.frame.minX)
            precondition(cell.ownerSlot.isHidden == accounts)
            precondition(cell.ownerLabel.isHidden == accounts)
            if !accounts {
                precondition(cell.ownerLabel.text == names[i])
                precondition(cell.ownerSlot.frame.maxX < cell.ownerLabel.frame.minX)
                precondition(cell.ownerLabel.frame.maxY <= cell.contentView.bounds.height)
                precondition(cell.unreadLabel.isHidden || !cell.previewLabel.frame.intersects(cell.unreadLabel.frame))
                precondition(cell.accessibilityLabel?.contains(names[i]) == true)
            }
        }
        let folder = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0]
        try! phase.write(to: folder.appendingPathComponent("phase"), atomically: true, encoding: .utf8)
        if step < 3 { self.advance(after: phase, step: step, folder: folder) }
    }

    private func advance(after phase: String, step: Int, folder: URL) {
        DispatchQueue.main.asyncAfter(deadline: .now() + 0.2) {
            if FileManager.default.fileExists(atPath: folder.appendingPathComponent(phase).path) {
                self.render(step + 1)
            } else {
                self.advance(after: phase, step: step, folder: folder)
            }
        }
    }
}

private final class InboxScene: UIResponder, UIWindowSceneDelegate {
    var window: UIWindow?
    func scene(_ scene: UIScene, willConnectTo session: UISceneSession, options connectionOptions: UIScene.ConnectionOptions) {
        guard let scene = scene as? UIWindowScene else { return }
        let window = UIWindow(windowScene: scene)
        window.rootViewController = InboxFixture()
        window.makeKeyAndVisible()
        self.window = window
    }
}

@main private final class InboxApp: UIResponder, UIApplicationDelegate {
    func application(_ application: UIApplication, configurationForConnecting session: UISceneSession, options: UIScene.ConnectionOptions) -> UISceneConfiguration {
        let config = UISceneConfiguration(name: "InboxRows", sessionRole: session.role)
        config.delegateClass = InboxScene.self
        return config
    }
}
