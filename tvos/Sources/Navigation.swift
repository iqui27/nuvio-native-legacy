enum TVFocus: Hashable {
    case menu(LibraryFilter)
    case hero
    case card(MediaTitle.ID)
    case back
}

struct TVNavigation {
    private(set) var filter = LibraryFilter.home
    private(set) var origin = TVFocus.hero
    private(set) var menu: LibraryFilter?
    private(set) var detail: MediaTitle?

    var target: TVFocus {
        if detail != nil { return .back }
        if let menu { return .menu(menu) }
        return origin
    }

    var handlesBack: Bool { detail != nil || menu != nil }

    mutating func didFocus(_ item: TVFocus?, active: Bool) {
        guard active, detail == nil, let item else { return }
        switch item {
        case .menu(let option):
            menu = option
        case .hero, .card:
            menu = nil
            origin = item
        case .back:
            break
        }
    }

    mutating func choose(_ option: LibraryFilter) {
        guard detail == nil else { return }
        if filter != option {
            filter = option
            origin = .hero
        }
        menu = nil
    }

    mutating func open(_ title: MediaTitle, from item: TVFocus) {
        guard detail == nil, item == .hero || item == .card(title.id) else { return }
        menu = nil
        origin = item
        detail = title
    }

    mutating func back() {
        detail = nil
        menu = nil
    }
}
