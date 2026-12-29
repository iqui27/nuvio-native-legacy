import Foundation

let directory = URL(fileURLWithPath: "Generated/Art", isDirectory: true)
let catalog = try Catalog(directory: directory)
let first = catalog.titles[0]
let featured = catalog.featured(for: .home)
precondition(featured.name == "The Invite")
precondition(MediaTitle(line: "sem|campos") == nil)
for title in catalog.titles {
    for path in [title.backdrop, title.poster, title.logo] where !path.isEmpty {
        precondition(FileManager.default.fileExists(atPath: directory.appendingPathComponent(path).path))
    }
}

for filter in LibraryFilter.allCases {
    let titles = catalog.selection(for: filter)
    precondition(titles.contains(catalog.featured(for: filter)))
    precondition(titles.contains { $0.progress == nil })
    precondition(titles.contains { $0.progress != nil })
    if filter == .movies { precondition(titles.allSatisfy { !$0.isSeries }) }
    if filter == .shows { precondition(titles.allSatisfy(\.isSeries)) }

    var navigation = TVNavigation()
    navigation.didFocus(.menu(filter), active: true)
    precondition(navigation.target == .menu(filter))
    navigation.choose(filter)
    precondition(navigation.filter == filter && navigation.target == .hero)
    navigation.open(catalog.featured(for: filter), from: .hero)
    precondition(navigation.target == .back)
    navigation.back()
    precondition(navigation.target == .hero && !navigation.handlesBack)

    for title in titles {
        let card = TVFocus.card(title.id)
        navigation.didFocus(card, active: true)
        navigation.didFocus(nil, active: true)
        navigation.didFocus(.hero, active: false)
        precondition(navigation.target == card)
        navigation.didFocus(.menu(.movies), active: true)
        navigation.didFocus(nil, active: false)
        precondition(navigation.handlesBack && navigation.target == .menu(.movies))
        navigation.back()
        precondition(navigation.target == card && navigation.filter == filter)
        navigation.open(title, from: card)
        navigation.open(first, from: .card(first.id))
        navigation.didFocus(.hero, active: true)
        navigation.didFocus(nil, active: false)
        precondition(navigation.target == .back && navigation.detail == title)
        navigation.back()
        precondition(navigation.target == card && navigation.filter == filter)
        precondition(!navigation.handlesBack)
    }
}
print("PASS catálogo, recursos, filtros, seleção única, suspensão e retorno para \(catalog.titles.count) títulos")

precondition(NuvioPalette(id: featured.id, preference: "").accent == NV_C_CTA_INVITE)
precondition(NuvioPalette(id: first.id, preference: "").accent == NV_C_ACCENT)
precondition(NuvioPalette(id: first.id, preference: String(NV_C_BLUE)).accent == NV_C_BLUE)
for shade in UInt32(0)...255 {
    let preference = String((shade << 24) | (shade << 16) | (shade << 8) | 255)
    let palette = NuvioPalette(id: first.id, preference: preference)
    precondition(NuvioPalette.contrast(palette.accent, NV_C_GLASS_BG) >= 3)
    precondition(NuvioPalette.contrast(palette.accent, palette.ink) >= 4.5)
}
print("PASS acento por título, preferência e contraste em 256 tons")

for scale: CGFloat in [1, 2] {
    for safeInset: CGFloat in [48, 60, 90] {
        let viewport = 1080 - 2 * safeInset - TVHomeLayout.clockHeight - CGFloat(NV_SP_ITEMS)
        let layout = TVHomeLayout(height: viewport)
        let heading = CGFloat(NV_TXT_SECTION_SIZE) * 1.5 + CGFloat(NV_SP_IN_BADGE)
        let rowChrome = heading + 2 * TVHomeLayout.cardInset
        let firstCardTop = layout.featureHeight + CGFloat(NV_SP_BLOCKS) + heading + TVHomeLayout.cardInset
        precondition(firstCardTop < viewport)
        let rows = layout.landscape.height + layout.poster.height + 2 * rowChrome + CGFloat(NV_SP_BLOCKS)
        precondition(rows <= viewport)
        for card in [layout.landscape, layout.poster] {
            let zoom = CGFloat(NV_FOCUS_SCALE)
            let growth = max(card.width, card.height) * (zoom - 1) / 2
            let overflow = ceil((growth + CGFloat(NV_FOCUS_RING_W) * zoom) * scale)
            precondition(overflow <= TVHomeLayout.cardInset * scale)
        }
    }
}
print("PASS margens de foco, início da primeira fileira e altura das duas fileiras em 1080p e 4K")
