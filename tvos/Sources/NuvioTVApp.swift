import SwiftUI

@main
struct NuvioTVApp: App {
    private let catalog = Bundle.main.resourceURL.flatMap {
        try? Catalog(directory: $0.appendingPathComponent("Art"))
    }

    var body: some Scene {
        WindowGroup {
            if let catalog {
                TVHome(catalog: catalog)
                    .preferredColorScheme(.dark)
            } else {
                Text(String(localized: "Nenhum resultado")).font(NuvioTokens.section)
            }
        }
    }
}

struct TVHome: View {
    private enum Section: Hashable { case feature, shelves }

    @Environment(\.scenePhase) private var phase
    @Environment(\.accessibilityReduceMotion) private var reduceMotion
    @AppStorage("NuvioAccent") private var accentPreference = ""
    @State private var navigation = TVNavigation()
    @FocusState private var focus: TVFocus?
    let catalog: Catalog

    private var featured: MediaTitle { catalog.featured(for: navigation.filter) }

    private var palette: NuvioPalette {
        let current = navigation.detail ?? featured
        return NuvioPalette(id: current.id, preference: accentPreference)
    }

    var body: some View {
        content
            .background {
                Stage(title: navigation.detail ?? featured,
                      dimmed: navigation.detail != nil || navigation.origin != .hero)
            }
            .foregroundStyle(NuvioTokens.text)
            .focusEffectDisabled()
            .defaultFocus($focus, .some(navigation.target))
            .onChange(of: focus) { _, item in
                navigation.didFocus(item, active: phase == .active)
            }
            .onChange(of: navigation.target) { _, target in
                if focus != target { focus = target }
            }
            .onChange(of: phase) { _, current in
                if current == .active { focus = navigation.target }
            }
            .onExitCommand(perform: exitAction)
    }

    private var exitAction: (() -> Void)? {
        guard navigation.handlesBack else { return nil }
        return { navigation.back() }
    }

    private var content: some View {
        GeometryReader { viewport in
            let insets = viewport.safeAreaInsets
            VStack(spacing: NuvioTokens.items) {
                header
                ZStack(alignment: .leading) {
                    home
                        .disabled(navigation.detail != nil)
                        .accessibilityHidden(navigation.detail != nil)
                        .opacity(navigation.detail == nil ? 1 : 0)
                    if let detail = navigation.detail {
                        details(detail).transition(.opacity)
                    }
                }
                .animation(NuvioTokens.fade, value: navigation.detail?.id)
            }
            .padding(.horizontal, max(0, NuvioTokens.safe - min(insets.leading, insets.trailing)))
            .padding(.vertical, max(0, NuvioTokens.safe - min(insets.top, insets.bottom)))
        }
    }

    private var header: some View {
        HStack {
            TimelineView(.everyMinute) { context in
                Text(context.date, style: .time)
                    .font(NuvioTokens.label).monospacedDigit()
                    .padding(.horizontal, NuvioTokens.blocks)
                    .frame(height: TVHomeLayout.clockHeight)
                    .modifier(Island())
            }
            .allowsHitTesting(false)
            Spacer()
            Image("Art/marcas/logo-novo-horizontal.png")
                .resizable().scaledToFit().frame(width: 164, height: TVHomeLayout.clockHeight)
                .accessibilityLabel("Nuvio")
        }
    }

    private var home: some View {
        let menuWidth = navigation.menu == nil ? TVHomeLayout.controlHeight : TVHomeLayout.expandedRowWidth
        return ZStack(alignment: .leading) {
            GeometryReader { frame in
                let layout = TVHomeLayout(height: frame.size.height)
                ScrollViewReader { scroll in
                    ScrollView(.vertical) {
                        VStack(alignment: .leading, spacing: NuvioTokens.blocks) {
                            hero
                                .padding(.bottom, NuvioTokens.columns)
                                .frame(height: layout.featureHeight, alignment: .bottomLeading)
                                .id(Section.feature)
                            shelves(layout)
                                .id(Section.shelves)
                        }
                    }
                    .scrollIndicators(.hidden)
                    .onChange(of: navigation.origin == .hero) { _, atTop in
                        withAnimation(reduceMotion ? nil : NuvioTokens.glide) {
                            scroll.scrollTo(atTop ? Section.feature : Section.shelves,
                                            anchor: atTop ? .top : .bottom)
                        }
                    }
                }
                .id(navigation.filter)
            }
            .padding(.leading, menuWidth + 2 * NuvioTokens.buttons + NuvioTokens.blocks)
            .opacity(navigation.menu == nil ? 1 : 0.5)
            .scaleEffect(navigation.menu != nil && !reduceMotion ? 0.98 : 1, anchor: .trailing)
            .animation(reduceMotion ? nil : NuvioTokens.focus, value: navigation.menu != nil)
            sidebar(width: menuWidth)
        }
    }

    private func sidebar(width: CGFloat) -> some View {
        let expanded = navigation.menu != nil
        return VStack(alignment: .leading, spacing: CGFloat(NV_SP_ICON_LABEL)) {
            ForEach(LibraryFilter.allCases, id: \.self) { option in
                let focused = focus == .menu(option)
                Button {
                    navigation.choose(option)
                } label: {
                    HStack(spacing: NuvioTokens.items) {
                        Image(systemName: option.symbol)
                            .frame(width: TVHomeLayout.controlHeight)
                            .overlay(alignment: .leading) {
                                if option == navigation.filter {
                                    Circle().fill(Color(nuvio: palette.accent))
                                        .frame(width: NuvioTokens.small, height: NuvioTokens.small)
                                        .padding(CGFloat(NV_SP_FLOW00_HAIRLINE))
                                        .background(NuvioTokens.dark, in: Circle())
                                        .padding(.leading, CGFloat(NV_SP_FLOW00_HAIRLINE))
                                }
                            }
                        if expanded {
                            Text(option.title).lineLimit(1).minimumScaleFactor(0.75)
                        }
                    }
                    .foregroundStyle(focused ? NuvioTokens.dark : NuvioTokens.text)
                    .font(NuvioTokens.section)
                    .frame(width: width, height: TVHomeLayout.controlHeight, alignment: .leading)
                    .background(focused ? NuvioTokens.text : .clear, in: Capsule())
                }
                .buttonStyle(TVButtonStyle(focused: focused))
                .accessibilityLabel(Text(option.title))
                .accessibilityAddTraits(option == navigation.filter ? .isSelected : [])
                .accessibilityIdentifier("menu-\(option)")
                .focused($focus, equals: .menu(option))
            }
        }
        .padding(NuvioTokens.buttons)
        .modifier(Island())
        .frame(maxHeight: .infinity, alignment: .top)
        .focusSection()
    }

    private var hero: some View {
        VStack(alignment: .leading, spacing: NuvioTokens.items) {
            if !featured.logo.isEmpty, let logo = UIImage(named: "Art/\(featured.logo)") {
                Image(uiImage: logo)
                    .renderingMode(.template)
                    .resizable().scaledToFit()
                    .frame(maxWidth: 520, maxHeight: 200, alignment: .leading)
                    .accessibilityLabel(Text(featured.name))
            } else {
                Text(featured.name).font(NuvioTokens.hero).lineLimit(1)
            }
            metadata(featured)
            Text(featured.synopsis)
                .font(NuvioTokens.body)
                .lineSpacing(NuvioTokens.small)
                .lineLimit(2)
                .frame(maxWidth: 680, alignment: .leading)
                .opacity(navigation.origin == .hero ? 1 : 0)
            TVAction(title: String(localized: "Ver detalhes"), symbol: "info.circle",
                     focused: focus == .hero, palette: palette) {
                navigation.open(featured, from: .hero)
            }
            .focused($focus, equals: .hero)
            .accessibilityIdentifier("hero")
        }
        .padding(.leading, NuvioTokens.items)
        .frame(maxWidth: .infinity, alignment: .leading)
        .focusSection()
    }

    private func shelves(_ layout: TVHomeLayout) -> some View {
        let titles = catalog.selection(for: navigation.filter)
        return VStack(alignment: .leading, spacing: NuvioTokens.blocks) {
            shelf(String(localized: "Continuar assistindo"),
                  titles: titles.filter { $0.progress != nil },
                  size: layout.landscape)
            shelf(String(localized: "Em alta"),
                  titles: titles.filter { $0.progress == nil },
                  size: layout.poster)
        }
    }

    private func shelf(_ heading: String, titles: [MediaTitle], size: CGSize) -> some View {
        VStack(alignment: .leading, spacing: NuvioTokens.small) {
            Text(heading).font(NuvioTokens.section).padding(.leading, NuvioTokens.items)
            ScrollView(.horizontal) {
                HStack(spacing: NuvioTokens.blocks) {
                    ForEach(titles) { title in
                        let item = TVFocus.card(title.id)
                        TitleCard(title: title,
                                  palette: NuvioPalette(id: title.id, preference: accentPreference),
                                  size: size, focused: focus == item) {
                            navigation.open(title, from: item)
                        }
                        .focused($focus, equals: item)
                    }
                }
                .padding(.vertical, TVHomeLayout.cardInset)
            }
            .contentMargins(.horizontal, TVHomeLayout.cardInset, for: .scrollContent)
            .scrollIndicators(.hidden)
            .frame(height: size.height + 2 * TVHomeLayout.cardInset)
            .focusSection()
        }
    }

    private func details(_ title: MediaTitle) -> some View {
        HStack(spacing: NuvioTokens.columns) {
            Artwork(path: title.poster)
                .frame(width: 316, height: 474)
                .clipShape(RoundedRectangle(cornerRadius: CGFloat(NV_R_TILE), style: .continuous))
            VStack(alignment: .leading, spacing: NuvioTokens.blocks) {
                Text(title.name).font(NuvioTokens.hero).lineLimit(2)
                metadata(title)
                Text(title.synopsis)
                    .font(NuvioTokens.body)
                    .lineSpacing(NuvioTokens.small)
                    .fixedSize(horizontal: false, vertical: true)
                TVAction(title: String(localized: "Voltar"), symbol: "chevron.backward",
                         focused: focus == .back, palette: palette) {
                    navigation.back()
                }
                .focused($focus, equals: .back)
                .accessibilityIdentifier("detail-back")
            }
            .frame(width: 660, alignment: .leading)
        }
        .padding(.leading, NuvioTokens.columns)
        .frame(maxWidth: .infinity, maxHeight: .infinity, alignment: .leading)
    }

    private func metadata(_ title: MediaTitle) -> some View {
        let kind = title.isSeries ? String(localized: "Série") : String(localized: "Filme")
        return Text("\(kind)  ·  \(title.metadata)")
            .font(NuvioTokens.body)
            .foregroundStyle(NuvioTokens.secondary)
    }
}
