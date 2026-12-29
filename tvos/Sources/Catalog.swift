import Foundation

enum LibraryFilter: CaseIterable {
    case home, movies, shows

    var title: String {
        switch self {
        case .home: String(localized: "Início")
        case .movies: String(localized: "Filmes")
        case .shows: String(localized: "Séries")
        }
    }

    var symbol: String {
        switch self {
        case .home: "house.fill"
        case .movies: "film.fill"
        case .shows: "tv.fill"
        }
    }
}

struct MediaTitle: Identifiable, Equatable {
    let id: String
    let backdrop: String
    let poster: String
    let logo: String
    let name: String
    let isSeries: Bool
    let metadata: String
    let synopsis: String
    let progress: Double?

    init?(line: Substring) {
        let fields = line.split(separator: "|", maxSplits: 7, omittingEmptySubsequences: false).map(String.init)
        guard fields.count == 8, !fields[0].isEmpty, !fields[3].isEmpty else { return nil }
        id = (fields[0] as NSString).deletingPathExtension
        backdrop = fields[0]
        poster = fields[1]
        logo = fields[2]
        name = fields[3]
        isSeries = fields[4].hasPrefix("Programa de TV")
        metadata = fields[5]
        synopsis = fields[7]
        progress = Self.sampleProgress[id]
    }

    private static let sampleProgress = [
        "00": 0.64, "01": 0.27, "02": 0.48, "03": 0.82,
        "04": 0.31, "05": 0.58, "06": 0.19, "15": 0.73
    ]
}

struct Catalog {
    let titles: [MediaTitle]

    init(directory: URL) throws {
        let file = directory.appendingPathComponent("catalogo.txt")
        let lines = try String(contentsOf: file, encoding: .utf8).split(whereSeparator: \.isNewline)
        titles = lines.compactMap(MediaTitle.init)
        guard !titles.isEmpty, titles.count == lines.count, Set(titles.map(\.id)).count == titles.count else {
            throw CocoaError(.fileReadCorruptFile)
        }
    }

    func selection(for filter: LibraryFilter) -> [MediaTitle] {
        switch filter {
        case .home: titles
        case .movies: titles.filter { !$0.isSeries }
        case .shows: titles.filter(\.isSeries)
        }
    }

    func featured(for filter: LibraryFilter) -> MediaTitle {
        let selection = selection(for: filter)
        return selection.first { $0.id == "08" } ?? selection.first ?? titles[0]
    }
}
