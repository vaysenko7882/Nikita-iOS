import Foundation
import Postbox
import SwiftSignalKit
internal import TelegramApi

func profileGiftVisibilityFailure(_ description: String) -> ProfileGiftVisibilityFailure {
    for prefix in ["FLOOD_WAIT_", "FLOOD_PREMIUM_WAIT_"] where description.hasPrefix(prefix) {
        if let seconds = Int32(description.dropFirst(prefix.count)) {
            return .floodWait(seconds)
        }
    }
    return .network
}

func profileGiftVisibilityEntry(flags: Int32, savedId: Int64?, msgId: Int32?, accountPeerId: EnginePeer.Id) -> (reference: StarGiftReference?, visible: Bool)? {
    if (flags & (1 << 9)) != 0 { return nil }
    let reference: StarGiftReference?
    if let savedId {
        reference = .peer(peerId: accountPeerId, id: savedId)
    } else if let msgId {
        reference = .message(messageId: MessageId(peerId: accountPeerId, namespace: Namespaces.Message.Cloud, id: msgId))
    } else {
        reference = nil
    }
    return (reference, (flags & (1 << 5)) == 0)
}

/// This operation is deliberately restricted to the account's own profile.
func _internal_setAllProfileGiftsVisible(account: Account, visible: Bool, cancel: Signal<Void, NoError>) -> Signal<ProfileGiftVisibilityProgress, NoError> {
    let queue = Queue(name: "ProfileGiftVisibility")
    return profileGiftVisibilityBatch(visible: visible, queue: queue, cancel: cancel, load: { offset in
        return account.network.request(Api.functions.payments.getSavedStarGifts(flags: 0,
            peer: .inputPeerSelf, collectionId: nil, offset: offset, limit: 100), automaticFloodWait: false)
        |> mapError { profileGiftVisibilityFailure($0.errorDescription) }
        |> timeout(30, queue: queue, alternate: .fail(.network))
        |> map { result -> ProfileGiftVisibilityPage<StarGiftReference> in
            switch result {
            case let .savedStarGifts(data):
                var gifts: [(reference: StarGiftReference?, visible: Bool)] = []
                for gift in data.gifts {
                    switch gift {
                    case let .savedStarGift(data):
                        // Refunded gifts cannot be changed. A message reference
                        // needs only its msgId; anonymous senders are supported.
                        if let gift = profileGiftVisibilityEntry(flags: data.flags, savedId: data.savedId, msgId: data.msgId, accountPeerId: account.peerId) {
                            gifts.append(gift)
                        }
                    }
                }
                return ProfileGiftVisibilityPage(gifts: gifts, nextOffset: data.nextOffset)
            }
        }
    }, update: { reference, visible in
        return account.postbox.transaction { transaction in
            return reference.apiStarGiftReference(transaction: transaction)
        }
        |> castError(ProfileGiftVisibilityFailure.self)
        |> mapToSignal { input -> Signal<Bool, ProfileGiftVisibilityFailure> in
            guard let input else { return .single(false) }
            return account.network.request(Api.functions.payments.saveStarGift(
                flags: visible ? 0 : (1 << 0), stargift: input), automaticFloodWait: false)
            |> mapError { profileGiftVisibilityFailure($0.errorDescription) }
            |> timeout(30, queue: queue, alternate: .fail(.network))
            |> map { result in
                if case .boolTrue = result { return true }
                return false
            }
        }
    })
}
