import Foundation

@main
struct InboxSelectionCheck {
    static func main() {
        let suite = "CodeGramInboxTests." + UUID().uuidString
        let defaults = UserDefaults(suiteName: suite)!
        defer { defaults.removePersistentDomain(forName: suite) }

        let sources = (0 ..< 5).map { CodeGramInboxSource(record: Int64($0) - 4, user: Int64($0) + 10, test: false) }
        let channel: Int64 = 8_589_934_610
        var state = CodeGramInboxSelection.load(from: defaults)
        precondition(state.keys.isEmpty)
        for source in sources {
            state.replace(source, with: [channel, 18, channel])
        }
        precondition(state.keys.count == 10)
        state.save(to: defaults)
        precondition(CodeGramInboxSelection.load(from: defaults) == state)
        state.remove(CodeGramInboxKey(source: sources[1], peer: channel))
        precondition(state.peers(for: sources[1]) == [18])
        precondition(state.peers(for: sources[0]) == [18, channel])
        state.replace(sources[0], with: [Int64.max])
        state.replace(sources[3], with: [])
        precondition(state.peers(for: sources[3]).isEmpty)
        precondition(state.keys.count == 6)
        precondition(state.peers(for: CodeGramInboxSource(record: -4, user: 10, test: true)).isEmpty)
        precondition(state.peers(for: CodeGramInboxSource(record: 44, user: 10, test: false)).isEmpty)
        precondition(state.peers(for: CodeGramInboxSource(record: -4, user: 77, test: false)).isEmpty)
        state.save(to: defaults)
        precondition(CodeGramInboxSelection.load(from: defaults) == state)
        precondition(CodeGramInboxMode.active(in: defaults) == nil)
        CodeGramInboxMode.select(sources[0], in: defaults)
        precondition(CodeGramInboxMode.active(in: UserDefaults(suiteName: suite)!) == sources[0])
        precondition(CodeGramInboxMode.active(in: defaults) != sources[1])
        CodeGramInboxMode.select(nil, in: defaults)
        precondition(CodeGramInboxMode.active(in: defaults) == nil)
        precondition(CodeGramInboxSelection.load(from: defaults) == state)
        for source in sources { state.replace(source, with: []) }
        state.save(to: defaults)
        precondition(CodeGramInboxSelection.load(from: defaults).keys.isEmpty)
        print("Unified chats: five sources, collisions, isolation, removal and persistence passed")
    }
}
