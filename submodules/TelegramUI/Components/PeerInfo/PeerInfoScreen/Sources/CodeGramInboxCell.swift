import UIKit

/// UIKit layout shared with the isolated simulator check. The controller supplies
/// live Telegram avatar nodes in the two slots, with their own account contexts.
class CodeGramInboxCell: UITableViewCell {
    let avatarSlot = UIView()
    let ownerSlot = UIView()
    let nameLabel = UILabel()
    let previewLabel = UILabel()
    let ownerLabel = UILabel()
    let timeLabel = UILabel()
    let unreadLabel = UILabel()

    override init(style: UITableViewCell.CellStyle, reuseIdentifier: String?) {
        super.init(style: style, reuseIdentifier: reuseIdentifier)
        self.nameLabel.font = .systemFont(ofSize: 17, weight: .semibold)
        self.previewLabel.font = .systemFont(ofSize: 15)
        self.ownerLabel.font = .systemFont(ofSize: 13, weight: .medium)
        self.timeLabel.font = .monospacedDigitSystemFont(ofSize: 12, weight: .regular)
        self.unreadLabel.font = .monospacedDigitSystemFont(ofSize: 13, weight: .semibold)
        self.unreadLabel.textAlignment = .center
        self.unreadLabel.layer.masksToBounds = true
        for view in [self.avatarSlot, self.ownerSlot, self.nameLabel, self.previewLabel, self.ownerLabel, self.timeLabel, self.unreadLabel] {
            self.contentView.addSubview(view)
        }
        self.isAccessibilityElement = true
        self.accessibilityTraits = .button
        self.separatorInset = UIEdgeInsets(top: 0, left: 80, bottom: 0, right: 0)
    }

    required init?(coder: NSCoder) {
        fatalError("init(coder:) is not supported")
    }

    func display(name: String, preview: String, owner: String?, time: String, unread: Int, marked: Bool, accent: UIColor, foreground: UIColor, secondary: UIColor, background: UIColor) {
        self.backgroundColor = background
        self.nameLabel.textColor = foreground
        self.previewLabel.textColor = secondary
        self.timeLabel.textColor = secondary
        self.ownerLabel.textColor = accent
        self.unreadLabel.backgroundColor = accent
        self.unreadLabel.textColor = background
        self.nameLabel.text = name
        self.previewLabel.text = preview
        self.ownerLabel.text = owner
        self.ownerSlot.isHidden = owner == nil
        self.ownerLabel.isHidden = owner == nil
        self.timeLabel.text = time
        self.unreadLabel.isHidden = unread == 0 && !marked
        self.unreadLabel.text = unread == 0 ? "" : (unread > 999 ? "999+" : String(unread))
        self.accessoryType = owner == nil ? .disclosureIndicator : .none
        var parts = [name]
        if let owner { parts.append("Аккаунт " + owner) }
        parts.append(contentsOf: [preview, time])
        if unread > 0 { parts.append("Непрочитанных сообщений " + String(unread)) }
        else if marked { parts.append("Не прочитано") }
        self.accessibilityLabel = parts.filter { !$0.isEmpty }.joined(separator: ", ")
        self.setNeedsLayout()
    }

    override func layoutSubviews() {
        super.layoutSubviews()
        let bounds = self.contentView.bounds
        let isAccount = self.ownerSlot.isHidden
        let y = floor(bounds.midY)
        let x: CGFloat = 80
        let end = bounds.width - (isAccount ? 4 : 16)
        let timeWidth = min(ceil(self.timeLabel.intrinsicContentSize.width), 90)
        let dot = self.unreadLabel.text?.isEmpty == true
        let badgeHeight: CGFloat = dot ? 10 : 22
        let badgeWidth = dot ? badgeHeight : max(badgeHeight, ceil(self.unreadLabel.intrinsicContentSize.width) + 12)
        let gap = self.unreadLabel.isHidden ? 0 : badgeWidth + 8
        self.avatarSlot.frame = CGRect(x: 12, y: y - 28, width: 56, height: 56)
        self.nameLabel.frame = CGRect(x: x, y: y - (isAccount ? 22 : 34), width: max(0, end - x - timeWidth - 8), height: 22)
        self.timeLabel.frame = CGRect(x: end - timeWidth, y: y - 32, width: timeWidth, height: 18)
        self.previewLabel.frame = CGRect(x: x, y: y + (isAccount ? 2 : -10), width: max(0, end - x - gap), height: 20)
        self.unreadLabel.frame = CGRect(x: end - badgeWidth, y: y - badgeHeight / 2, width: badgeWidth, height: badgeHeight)
        self.unreadLabel.layer.cornerRadius = badgeHeight / 2
        self.ownerSlot.frame = CGRect(x: x, y: y + 14, width: 20, height: 20)
        self.ownerLabel.frame = CGRect(x: x + 26, y: y + 14, width: max(0, end - x - 26), height: 20)
    }
}
