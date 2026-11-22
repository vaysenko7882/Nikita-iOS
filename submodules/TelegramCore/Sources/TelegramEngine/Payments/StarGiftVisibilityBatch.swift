import Foundation
import SwiftSignalKit

public enum ProfileGiftVisibilityFailure: Error, Equatable {
    case network
    case floodWait(Int32)
    case incompleteList
}

public enum ProfileGiftVisibilityProgress: Equatable {
    case loading
    case updating(changed: Int, total: Int)
    case completed(changed: Int, unavailable: Int)
    case cancelled(changed: Int, total: Int)
    case failed(changed: Int, total: Int, reason: ProfileGiftVisibilityFailure)
}

struct ProfileGiftVisibilityPage<Reference: Hashable> {
    let gifts: [(reference: Reference?, visible: Bool)]
    let nextOffset: String?
}

/// Enumerates an unfiltered snapshot before changing visibility. Updating a
/// filtered page as it is read would move its offsets and skip gifts.
final class ProfileGiftVisibilityBatch<Reference: Hashable> {
    private let queue: Queue
    private let visible: Bool
    private let delay: Double
    private let load: (String) -> Signal<ProfileGiftVisibilityPage<Reference>, ProfileGiftVisibilityFailure>
    private let update: (Reference, Bool) -> Signal<Bool, ProfileGiftVisibilityFailure>
    private let subscriber: Subscriber<ProfileGiftVisibilityProgress, NoError>
    private let request = MetaDisposable()
    private let cancellation = MetaDisposable()
    private let cancel: Signal<Void, NoError>
    private var disposed = false
    private var cancelRequested = false
    private var updating = false
    private var offsets = Set<String>()
    private var order: [Reference] = []
    private var visibility: [Reference: Bool] = [:]
    private var unavailable = 0
    private var targets: [Reference] = []
    private var changed = 0

    init(queue: Queue, visible: Bool, delay: Double, cancel: Signal<Void, NoError>,
        load: @escaping (String) -> Signal<ProfileGiftVisibilityPage<Reference>, ProfileGiftVisibilityFailure>,
        update: @escaping (Reference, Bool) -> Signal<Bool, ProfileGiftVisibilityFailure>,
        subscriber: Subscriber<ProfileGiftVisibilityProgress, NoError>) {
        self.queue = queue
        self.visible = visible
        self.delay = delay
        self.cancel = cancel
        self.load = load
        self.update = update
        self.subscriber = subscriber
    }

    func start() {
        self.cancellation.set(self.cancel.start(next: { [weak self] in
            guard let self else { return }
            self.queue.justDispatch {
                self.cancelRequested = true
                if !self.updating { self.finishCancelled() }
            }
        }))
        guard !self.disposed else { return }
        self.subscriber.putNext(.loading)
        self.loadPage(offset: "")
    }

    func dispose() {
        self.disposed = true
        self.request.dispose()
        self.cancellation.dispose()
    }

    private func finishCancelled() {
        guard !self.disposed else { return }
        self.subscriber.putNext(.cancelled(changed: self.changed, total: self.targets.count))
        self.subscriber.putCompletion()
        self.dispose()
    }

    private func fail(_ reason: ProfileGiftVisibilityFailure) {
        guard !self.disposed else { return }
        if self.cancelRequested { self.finishCancelled(); return }
        self.subscriber.putNext(.failed(changed: self.changed, total: self.targets.count, reason: reason))
        self.subscriber.putCompletion()
        self.dispose()
    }

    private func loadPage(offset: String) {
        guard !self.disposed else { return }
        guard self.offsets.insert(offset).inserted else {
            self.fail(.incompleteList)
            return
        }
        let response = ProfileGiftVisibilityResponse()
        self.request.set((self.load(offset) |> take(1)).start(next: { [weak self] page in
            guard let self else { return }
            self.queue.justDispatch {
                guard !self.disposed else { return }
                response.received = true
                for gift in page.gifts {
                    guard let reference = gift.reference else {
                        if gift.visible != self.visible { self.unavailable += 1 }
                        continue
                    }
                    if self.visibility[reference] == nil { self.order.append(reference) }
                    self.visibility[reference] = gift.visible
                }
                if let nextOffset = page.nextOffset, !nextOffset.isEmpty {
                    self.loadPage(offset: nextOffset)
                } else {
                    self.targets = self.order.filter { self.visibility[$0] != self.visible }
                    self.updating = true
                    self.subscriber.putNext(.updating(changed: 0, total: self.targets.count))
                    self.updateNext()
                }
            }
        }, error: { [weak self] error in
            guard let self else { return }
            self.queue.justDispatch { self.fail(error) }
        }, completed: { [weak self] in
            guard let self else { return }
            self.queue.justDispatch {
                if !response.received { self.fail(.network) }
            }
        }))
    }

    private func updateNext() {
        guard !self.disposed else { return }
        if self.cancelRequested { self.finishCancelled(); return }
        guard self.changed < self.targets.count else {
            self.subscriber.putNext(.completed(changed: self.changed, unavailable: self.unavailable))
            self.subscriber.putCompletion()
            self.dispose()
            return
        }
        let response = ProfileGiftVisibilityResponse()
        self.request.set((self.update(self.targets[self.changed], self.visible) |> take(1)).start(next: { [weak self] success in
            guard let self else { return }
            self.queue.justDispatch {
                guard !self.disposed else { return }
                response.received = true
                guard success else { self.fail(.network); return }
                self.changed += 1
                self.subscriber.putNext(.updating(changed: self.changed, total: self.targets.count))
                self.queue.after(self.delay) { self.updateNext() }
            }
        }, error: { [weak self] error in
            guard let self else { return }
            self.queue.justDispatch { self.fail(error) }
        }, completed: { [weak self] in
            guard let self else { return }
            self.queue.justDispatch {
                if !response.received { self.fail(.network) }
            }
        }))
    }
}

private final class ProfileGiftVisibilityResponse {
    var received = false
}

func profileGiftVisibilityBatch<Reference: Hashable>(
    visible: Bool,
    queue: Queue,
    delay: Double = 0.15,
    cancel: Signal<Void, NoError> = .never(),
    load: @escaping (String) -> Signal<ProfileGiftVisibilityPage<Reference>, ProfileGiftVisibilityFailure>,
    update: @escaping (Reference, Bool) -> Signal<Bool, ProfileGiftVisibilityFailure>
) -> Signal<ProfileGiftVisibilityProgress, NoError> {
    return Signal { subscriber in
        let batch = ProfileGiftVisibilityBatch(queue: queue, visible: visible, delay: delay, cancel: cancel,
            load: load, update: update, subscriber: subscriber)
        queue.justDispatch { batch.start() }
        return ActionDisposable { queue.justDispatch { batch.dispose() } }
    }
}
