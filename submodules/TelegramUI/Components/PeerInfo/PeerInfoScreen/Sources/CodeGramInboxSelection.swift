import Foundation

/// A login has a local record as well as a Telegram identity. Neither a fresh
/// login nor the same user on the test DC should inherit someone else's rows.
struct CodeGramInboxSource: Codable, Hashable {
    let record: Int64
    let user: Int64
    let test: Bool
}

struct CodeGramInboxKey: Codable, Hashable {
    let source: CodeGramInboxSource
    let peer: Int64
}

/// Local selection only. Names, previews, avatars and authorization data stay
/// in their respective accounts. Saving one picker preserves every other one.
struct CodeGramInboxSelection: Codable, Equatable {
    private(set) var keys: Set<CodeGramInboxKey> = []

    func peers(for source: CodeGramInboxSource) -> [Int64] {
        return self.keys.compactMap { $0.source == source ? $0.peer : nil }.sorted()
    }

    mutating func replace(_ source: CodeGramInboxSource, with ids: [Int64]) {
        self.keys = self.keys.filter { $0.source != source }
        self.keys.formUnion(ids.map { CodeGramInboxKey(source: source, peer: $0) })
    }

    mutating func remove(_ key: CodeGramInboxKey) {
        self.keys.remove(key)
    }

    private static let storeKey = "codegram.unifiedChats.selection.v1"

    static func load(from defaults: UserDefaults = .standard) -> CodeGramInboxSelection {
        guard let data = defaults.data(forKey: self.storeKey),
              let selection = try? JSONDecoder().decode(Self.self, from: data) else {
            return Self()
        }
        return selection
    }

    func save(to defaults: UserDefaults = .standard) {
        if self.keys.isEmpty {
            defaults.removeObject(forKey: Self.storeKey)
        } else if let data = try? JSONEncoder().encode(self) {
            defaults.set(data, forKey: Self.storeKey)
        }
    }
}

/// Bind the last active profile to the login that hosted it.
enum CodeGramInboxMode {
    private static let key = "codegram.unifiedChats.activeSource.v1"

    static func active(in defaults: UserDefaults = .standard) -> CodeGramInboxSource? {
        guard let data = defaults.data(forKey: key) else { return nil }
        return try? JSONDecoder().decode(CodeGramInboxSource.self, from: data)
    }

    static func select(_ source: CodeGramInboxSource?, in defaults: UserDefaults = .standard) {
        if let source, let data = try? JSONEncoder().encode(source) {
            defaults.set(data, forKey: key)
        } else {
            defaults.removeObject(forKey: key)
        }
    }
}
