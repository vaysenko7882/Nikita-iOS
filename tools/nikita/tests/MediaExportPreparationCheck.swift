import Foundation

@main enum MediaExportPreparationCheck {
    static func main() throws {
        let fm = FileManager.default
        let root = fm.temporaryDirectory.appendingPathComponent("CodeGramExportPreparation-" + UUID().uuidString)
        try fm.createDirectory(at: root, withIntermediateDirectories: false)
        defer { try? fm.removeItem(at: root) }
        let source = root.appendingPathComponent("resource")
        let bytes = Data((0 ..< 65536).map { UInt8($0 % 251) })
        try bytes.write(to: source)
        var calls = 0
        var snapshot: CodeGramExportFile?
        let preparation = CodeGramMediaExportPreparation { result in
            calls += 1
            if case let .success(file) = result { snapshot = file }
        }
        preparation.snapshot(path: source.path, fileName: "photo.jpg")
        preparation.fail(.downloadFailed)
        preparation.fail(.timedOut)
        precondition(calls == 1 && snapshot != nil, "A late fetch error replaced a cached export")
        try fm.removeItem(at: source)
        let copied = try Data(contentsOf: snapshot!.url)
        precondition(copied == bytes, "Export still depended on a cache file after its callback")
        snapshot!.dispose()
        snapshot = nil

        try bytes.write(to: source)
        let alias = root.appendingPathComponent("resource-alias")
        try fm.createSymbolicLink(at: alias, withDestinationURL: source)
        var aliasCopy: CodeGramExportFile?
        let aliasPreparation = CodeGramMediaExportPreparation { result in
            if case let .success(file) = result { aliasCopy = file }
        }
        aliasPreparation.snapshot(path: alias.path, fileName: "photo.jpg")
        try fm.removeItem(at: alias)
        try fm.removeItem(at: source)
        precondition(aliasCopy != nil)
        let aliasBytes = try Data(contentsOf: aliasCopy!.url)
        precondition(aliasBytes == bytes, "Export copied a symbolic link instead of owning the bytes")
        aliasCopy!.dispose()

        let empty = root.appendingPathComponent("empty")
        try Data().write(to: empty)
        var failures: [CodeGramMediaExportFailure] = []
        let emptyPreparation = CodeGramMediaExportPreparation { result in
            if case let .failure(error) = result { failures.append(error) }
        }
        emptyPreparation.snapshot(path: empty.path, fileName: "photo.jpg")
        emptyPreparation.fail(.downloadFailed)
        precondition(failures.count == 1)
        guard case .emptyResource = failures[0] else { preconditionFailure("An empty resource was reported as a network error") }

        let cancelled = CodeGramMediaExportPreparation { _ in preconditionFailure("A cancelled export delivered a result") }
        cancelled.cancel()
        cancelled.snapshot(path: empty.path, fileName: "photo.jpg")
        cancelled.fail(.timedOut)

        for _ in 0 ..< 100 {
            let countLock = NSLock()
            var results = 0
            let concurrent = CodeGramMediaExportPreparation { _ in
                countLock.lock()
                results += 1
                countLock.unlock()
            }
            DispatchQueue.concurrentPerform(iterations: 8) { i in
                if i.isMultiple(of: 2) { concurrent.fail(.downloadFailed) }
                else { concurrent.snapshot(path: empty.path, fileName: "photo.jpg") }
            }
            precondition(results == 1, "The same export delivered multiple results")
        }
        print("Export preparation passed: cached snapshot, cache deletion, symbolic links, empty data, cancellation and concurrent completion.")
    }
}
