import XCTest
import SwiftSignalKit
import Postbox
@testable import TelegramCore

final class ProfileGiftVisibilityBatchTests: XCTestCase {
    private typealias Page = ProfileGiftVisibilityPage<Int>
    private typealias Failure = ProfileGiftVisibilityFailure

    private func run(visible: Bool = false, queue: Queue = Queue(name: "GiftVisibilityTest"), cancel: Signal<Void, NoError> = .never(), load: @escaping (String) -> Signal<Page, Failure>, update: @escaping (Int, Bool) -> Signal<Bool, Failure>) -> [ProfileGiftVisibilityProgress] {
        let done = self.expectation(description: "batch completed")
        var progress: [ProfileGiftVisibilityProgress] = []
        let disposable = profileGiftVisibilityBatch(visible: visible, queue: queue, delay: 0, cancel: cancel, load: load, update: update).start(next: {
            progress.append($0)
        }, completed: {
            done.fulfill()
        })
        self.wait(for: [done], timeout: 10)
        disposable.dispose()
        queue.sync {}
        return progress
    }

    func testEnumeratesEveryPageBeforeUpdatingAndUsesGiftReferences() {
        var loads: [String] = []
        var writes: [Int] = []
        let progress = self.run(load: { offset in
            loads.append(offset)
            let page = Int(offset) ?? 0
            let gifts = (0 ..< 100).map { (reference: Optional(page * 100 + $0), visible: true) }
            return .single(Page(gifts: gifts, nextOffset: page == 2 ? nil : String(page + 1)))
        }, update: { reference, visible in
            XCTAssertEqual(loads, ["", "1", "2"], "No writes before the complete snapshot")
            XCTAssertFalse(visible)
            writes.append(reference)
            return .single(true)
        })
        XCTAssertEqual(writes, Array(0 ..< 300))
        XCTAssertEqual(progress.last, .completed(changed: 300, unavailable: 0))
    }

    func testDuplicateReferencesAndAlreadyMatchingGiftsAreNotWrittenTwice() {
        var writes: [Int] = []
        let progress = self.run(visible: true, load: { offset in
            if offset.isEmpty {
                return .single(Page(gifts: [(1, false), (2, true), (3, false)], nextOffset: "next"))
            }
            return .single(Page(gifts: [(1, false), (3, true), (4, false)], nextOffset: nil))
        }, update: { reference, visible in
            XCTAssertTrue(visible)
            writes.append(reference)
            return .single(true)
        })
        XCTAssertEqual(writes, [1, 4])
        XCTAssertEqual(progress.last, .completed(changed: 2, unavailable: 0))
    }

    func testNoChangesWhenEveryGiftAlreadyMatches() {
        let progress = self.run(load: { _ in
            .single(Page(gifts: [(1, false), (2, false)], nextOffset: nil))
        }, update: { _, _ in
            XCTFail("No unnecessary RPC")
            return .single(true)
        })
        XCTAssertEqual(progress.last, .completed(changed: 0, unavailable: 0))
    }

    func testUnaddressableGiftsAreReportedWithoutClaimingSuccess() {
        let progress = self.run(load: { _ in
            .single(Page(gifts: [(nil, true), (nil, false), (1, true)], nextOffset: nil))
        }, update: { reference, _ in
            XCTAssertEqual(reference, 1)
            return .single(true)
        })
        XCTAssertEqual(progress.last, .completed(changed: 1, unavailable: 1))
    }

    func testLatePageFailureDoesNotLeaveHalfTheListChanged() {
        let progress = self.run(load: { offset in
            if offset.isEmpty { return .single(Page(gifts: [(1, true)], nextOffset: "next")) }
            return .fail(.network)
        }, update: { _, _ in
            XCTFail("Incomplete snapshots must not change any gifts")
            return .single(true)
        })
        XCTAssertEqual(progress.last, .failed(changed: 0, total: 0, reason: .network))
    }

    func testRepeatedCursorStopsInsteadOfLooping() {
        var loads = 0
        let progress = self.run(load: { _ in
            loads += 1
            return .single(Page(gifts: [(1, true)], nextOffset: "same"))
        }, update: { _, _ in
            XCTFail("Repeated cursors must not change gifts")
            return .single(true)
        })
        XCTAssertEqual(loads, 2)
        XCTAssertEqual(progress.last, .failed(changed: 0, total: 0, reason: .incompleteList))
    }

    func testEmptyReadResponseIsNotSuccessfulCompletion() {
        let progress = self.run(load: { _ in .complete() }, update: { _, _ in
            XCTFail("No snapshot was received")
            return .single(true)
        })
        XCTAssertEqual(progress.last, .failed(changed: 0, total: 0, reason: .network))
    }

    func testFalseWriteResponseStopsAtConfirmedCount() {
        var writes: [Int] = []
        let progress = self.run(load: { _ in
            .single(Page(gifts: [(1, true), (2, true), (3, true)], nextOffset: nil))
        }, update: { reference, _ in
            writes.append(reference)
            return .single(reference != 2)
        })
        XCTAssertEqual(writes, [1, 2])
        XCTAssertEqual(progress.last, .failed(changed: 1, total: 3, reason: .network))
    }

    func testFloodWaitStopsWithoutAutomaticRetry() {
        var writes: [Int] = []
        let progress = self.run(load: { _ in
            .single(Page(gifts: [(1, true), (2, true), (3, true)], nextOffset: nil))
        }, update: { reference, _ in
            writes.append(reference)
            return reference == 2 ? .fail(.floodWait(42)) : .single(true)
        })
        XCTAssertEqual(writes, [1, 2])
        XCTAssertEqual(progress.last, .failed(changed: 1, total: 3, reason: .floodWait(42)))
    }

    func testEmptyWriteResponseIsNotCountedAsAChange() {
        let progress = self.run(load: { _ in
            .single(Page(gifts: [(1, true)], nextOffset: nil))
        }, update: { _, _ in .complete() })
        XCTAssertEqual(progress.last, .failed(changed: 0, total: 1, reason: .network))
    }

    func testCancellationDuringFetchCancelsTheReadAndDoesNotWrite() {
        let queue = Queue(name: "GiftVisibilityCancelRead")
        let cancel = ValuePipe<Void>()
        let read = self.expectation(description: "read started")
        let done = self.expectation(description: "cancelled")
        var readDisposed = false
        var progress: [ProfileGiftVisibilityProgress] = []
        let disposable = profileGiftVisibilityBatch(visible: false, queue: queue, delay: 0, cancel: cancel.signal(), load: { _ -> Signal<Page, Failure> in
            Signal { _ in
                read.fulfill()
                return ActionDisposable { readDisposed = true }
            }
        }, update: { _, _ in
            XCTFail("A cancelled snapshot cannot be written")
            return .single(true)
        }).start(next: { progress.append($0) }, completed: { done.fulfill() })
        self.wait(for: [read], timeout: 5)
        cancel.putNext(())
        self.wait(for: [done], timeout: 5)
        queue.sync {}
        XCTAssertTrue(readDisposed)
        XCTAssertEqual(progress.last, .cancelled(changed: 0, total: 0))
        disposable.dispose()
    }

    func testCancellationWaitsForCurrentWriteAcknowledgement() {
        let queue = Queue(name: "GiftVisibilityCancelWrite")
        let cancel = ValuePipe<Void>()
        let writing = self.expectation(description: "write started")
        let done = self.expectation(description: "cancelled after acknowledgement")
        var pending: Subscriber<Bool, Failure>?
        var progress: [ProfileGiftVisibilityProgress] = []
        var writes = 0
        let disposable = profileGiftVisibilityBatch(visible: true, queue: queue, delay: 0, cancel: cancel.signal(), load: { _ in
            .single(Page(gifts: [(1, false), (2, false)], nextOffset: nil))
        }, update: { _, _ in
            writes += 1
            return Signal { subscriber in
                pending = subscriber
                writing.fulfill()
                return EmptyDisposable
            }
        }).start(next: { progress.append($0) }, completed: { done.fulfill() })
        self.wait(for: [writing], timeout: 5)
        cancel.putNext(())
        queue.sync {
            XCTAssertEqual(writes, 1)
            XCTAssertEqual(progress.last, .updating(changed: 0, total: 2))
            pending?.putNext(true)
            pending?.putCompletion()
        }
        self.wait(for: [done], timeout: 5)
        queue.sync {}
        XCTAssertEqual(writes, 1, "Do not send another request after cancelling")
        XCTAssertEqual(progress.last, .cancelled(changed: 1, total: 2))
        disposable.dispose()
    }

    func testDisposalCancelsInFlightReadWithoutDeliveringMoreEvents() {
        let queue = Queue(name: "GiftVisibilityDispose")
        let reading = self.expectation(description: "read started")
        var pending: Subscriber<Page, Failure>?
        var readDisposed = false
        var progress: [ProfileGiftVisibilityProgress] = []
        let disposable = profileGiftVisibilityBatch(visible: false, queue: queue, delay: 0, load: { _ in
            Signal { subscriber in
                pending = subscriber
                reading.fulfill()
                return ActionDisposable { readDisposed = true }
            }
        }, update: { _, _ in
            XCTFail("Disposed batch cannot write")
            return .single(true)
        }).start(next: { progress.append($0) }, completed: { XCTFail("Disposed subscription cannot complete") })
        self.wait(for: [reading], timeout: 5)
        disposable.dispose()
        queue.sync {
            XCTAssertTrue(readDisposed)
            pending?.putNext(Page(gifts: [(1, true)], nextOffset: nil))
            pending?.putCompletion()
        }
        queue.sync {}
        XCTAssertEqual(progress, [.loading])
    }

    func testManySynchronousPagesAndWritesDoNotRecurseOrCancelTheNextRequest() {
        var writes = 0
        let progress = self.run(load: { offset in
            let index = Int(offset) ?? 0
            return .single(Page(gifts: [(index, true)], nextOffset: index == 1999 ? nil : String(index + 1)))
        }, update: { _, _ in
            writes += 1
            return .single(true)
        })
        XCTAssertEqual(writes, 2000)
        XCTAssertEqual(progress.last, .completed(changed: 2000, unavailable: 0))
    }

    func testAnonymousMessageAndSavedReferencesBelongToTheAccount() {
        let peerId = PeerId(namespace: Namespaces.Peer.CloudUser, id: PeerId.Id._internalFromInt64Value(123))
        let message = profileGiftVisibilityEntry(flags: 0, savedId: nil, msgId: 37, accountPeerId: peerId)
        XCTAssertEqual(message.reference, .message(messageId: MessageId(peerId: peerId, namespace: Namespaces.Message.Cloud, id: 37)))
        XCTAssertEqual(message.visible, true)
        let saved = profileGiftVisibilityEntry(flags: 1 << 5, savedId: 99, msgId: 37, accountPeerId: peerId)
        XCTAssertEqual(saved.reference, .peer(peerId: peerId, id: 99))
        XCTAssertEqual(saved.visible, false)
    }

    func testDowngradedGiftsAreIncludedAndMissingReferencesRemainUnavailable() {
        let peerId = PeerId(namespace: Namespaces.Peer.CloudUser, id: PeerId.Id._internalFromInt64Value(123))
        let downgraded = profileGiftVisibilityEntry(flags: 1 << 9, savedId: nil, msgId: 37, accountPeerId: peerId)
        XCTAssertEqual(downgraded.reference, .message(messageId: MessageId(peerId: peerId, namespace: Namespaces.Message.Cloud, id: 37)))
        XCTAssertEqual(downgraded.visible, true)
        let missing = profileGiftVisibilityEntry(flags: 0, savedId: nil, msgId: nil, accountPeerId: peerId)
        XCTAssertNil(missing.reference)
        XCTAssertEqual(missing.visible, true)
    }

    func testFloodWaitErrorsPreserveServerDelay() {
        XCTAssertEqual(profileGiftVisibilityFailure("FLOOD_WAIT_42"), .floodWait(42))
        XCTAssertEqual(profileGiftVisibilityFailure("FLOOD_PREMIUM_WAIT_7"), .floodWait(7))
        XCTAssertEqual(profileGiftVisibilityFailure("FLOOD_WAIT_bad"), .network)
        XCTAssertEqual(profileGiftVisibilityFailure("TIMEOUT"), .network)
    }
}
