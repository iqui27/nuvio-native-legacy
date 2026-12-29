sub init()
    nodes = [
        "page", "hero", "backdrop", "scrim", "logo", "headline", "meta", "description", "button", "border", "verb", "source"
        "shelves", "heading", "counter", "rows", "dots", "nextRow", "peek", "clock", "clockBase", "clockTimer"
        "notice", "noticeBase", "noticeText", "noticeTimer", "drawer", "menuBase", "veil", "entries", "cursor"
        "video", "loading", "bufferTimer"
    ]
    for each name in nodes
        m[name] = m.top.findNode(name)
    end for
    m.theme = nuvioTokens()
    m.catalog = ParseJson(ReadAsciiFile("pkg:/images/catalog.json"))
    m.feature = 0
    m.selection = [0, 0]
    m.accentIndex = 0
    m.exiting = false
    m.mode = "hero"
    configureTheme()
    createMenu()
    createRows()
    m.clockTimer.observeField("fire", "refreshClock")
    m.noticeTimer.observeField("fire", "hideNotice")
    m.bufferTimer.observeField("fire", "onBufferTimeout")
    m.video.observeField("state", "onVideoState")
    m.logo.observeField("loadStatus", "onLogoStatus")
    refreshClock()
    m.clockTimer.control = "start"
    showHome("hero")
end sub

sub configureTheme()
    theme = m.theme
    m.top.backgroundUri = ""
    m.top.backgroundColor = theme.NV_C_BG
    m.global.addFields({
        accent: theme.NV_C_ACCENT
        reduced: false
        cardTheme: {
            size: theme.NV_TXT_LABEL_SIZE, weight: theme.NV_TXT_LABEL_WEIGHT
            captionSize: theme.NV_TXT_CAPTION_SIZE, captionWeight: theme.NV_TXT_CAPTION_STRONG_WEIGHT
            text: theme.NV_C_GLASS_FG, track: theme.NV_C_GLASS_FG_32, panel: theme.panel
            surface: theme.NV_C_SOLID_INFO, zoom: theme.NV_FOCUS_SCALE
        }
    })
    applyText(m.headline, theme.NV_TXT_HERO_SIZE, theme.NV_TXT_HERO_WEIGHT, theme.NV_C_GLASS_FG)
    applyText(m.meta, theme.NV_TXT_BODY_L_SIZE, theme.NV_TXT_BODY_L_WEIGHT, theme.NV_C_GLASS_FG)
    applyText(m.description, theme.NV_TXT_BODY_SIZE, theme.NV_TXT_BODY_WEIGHT, theme.NV_C_GLASS_FG)
    applyText(m.verb, theme.NV_TXT_LABEL_SIZE, theme.NV_TXT_TITLE_WEIGHT, theme.NV_C_GLASS_BG)
    applyText(m.source, theme.NV_TXT_BODY_L_SIZE, theme.NV_TXT_BODY_L_WEIGHT, theme.NV_C_TEXT_SECONDARY)
    applyText(m.heading, theme.NV_TXT_TITLE_SIZE, theme.NV_TXT_TITLE_WEIGHT, theme.NV_C_GLASS_FG)
    applyText(m.counter, theme.NV_TXT_LABEL_S_SIZE, theme.NV_TXT_LABEL_S_WEIGHT, theme.NV_C_GLASS_FG)
    applyText(m.nextRow, theme.NV_TXT_TITLE_SIZE, theme.NV_TXT_TITLE_WEIGHT, theme.NV_C_TEXT_SECONDARY)
    applyText(m.clock, theme.NV_TXT_NUM_SIZE, theme.NV_TXT_NUM_WEIGHT, theme.NV_C_GLASS_FG)
    applyText(m.noticeText, theme.NV_TXT_LABEL_SIZE, theme.NV_TXT_LABEL_WEIGHT, theme.NV_C_GLASS_FG)
    applyText(m.loading, theme.NV_TXT_TITLE_SIZE, theme.NV_TXT_TITLE_WEIGHT, theme.NV_C_GLASS_FG)
    m.border.blendColor = theme.NV_C_STROKE_SOFT
    m.clockBase.blendColor = theme.panel
    m.noticeBase.blendColor = theme.NV_C_GLASS_SOLID
    m.menuBase.blendColor = theme.panel
    m.veil.color = theme.NV_C_VEU_TELA_SOLIDO
    m.cursor.blendColor = theme.action
end sub

sub refreshClock()
    now = CreateObject("roDateTime")
    now.toLocalTime()
    m.clock.text = right("0" + now.getHours().toStr(), 2) + ":" + right("0" + now.getMinutes().toStr(), 2)
end sub

sub showNotice(message as string)
    m.noticeText.text = message
    m.notice.visible = true
    m.noticeTimer.control = "start"
end sub

sub hideNotice()
    m.exiting = false
    m.notice.visible = false
    m.noticeTimer.control = "stop"
end sub

sub createRows()
    root = CreateObject("roSGNode", "ContentNode")
    for each section in m.catalog.rows
        row = root.createChild("ContentNode")
        row.title = section.title
        for each slug in section.items
            item = m.catalog.items[slug]
            if item.position = invalid then item.position = 0
            card = row.createChild("ContentNode")
            card.id = slug
            card.title = item.title
            card.length = m.catalog.duration
            card.playStart = item.position
            card.addFields({wide: root.getChildCount() = 1})
            if card.wide
                card.hdPosterUrl = "pkg:/images/" + slug + "-wide.png"
            else if item.noPoster <> true
                card.hdPosterUrl = "pkg:/images/" + slug + "-poster.png"
            end if
        end for
    end for
    for index = 0 to m.catalog.featured.count() - 1
        dot = m.dots.createChild("Poster")
        dot.uri = "pkg:/images/dot.png"
        dot.width = 12
        dot.height = 12
        dot.translation = [index * 30, 0]
    end for
    posters = root.getChild(1)
    for index = 0 to 6
        if index >= posters.getChildCount() then exit for
        preview = m.peek.createChild("Poster")
        preview.width = 212
        preview.height = 322
        preview.translation = [244 * index, 0]
        preview.uri = posters.getChild(index).hdPosterUrl
    end for
    m.rows.content = root
    m.rows.observeField("rowItemFocused", "onRowFocus")
    m.rows.observeField("rowItemSelected", "onRowSelect")
end sub

sub onRowFocus(event as object)
    if m.mode <> "rows" then return
    m.selection = event.getData()
    refreshHome()
end sub

sub onRowSelect(event as object)
    if m.mode <> "rows" then return
    m.selection = event.getData()
    if m.selection[0] = 0
        playSample(selectedSlug())
    else
        showDetails(selectedSlug())
    end if
end sub

function selectedSlug() as string
    return m.catalog.rows[m.selection[0]].items[m.selection[1]]
end function

sub showTitle(slug as string)
    item = m.catalog.items[slug]
    m.headline.text = item.title
    m.meta.text = item.meta
    m.description.text = item.description
    m.backdrop.visible = item.noBackdrop <> true
    if m.backdrop.visible then m.backdrop.uri = "pkg:/images/" + slug + "-hero.jpg"
    m.logo.visible = item.logo = true
    if m.logo.visible then m.logo.uri = "pkg:/images/" + slug + "-logo.png"
    onLogoStatus()
end sub

sub onLogoStatus()
    m.headline.visible = not m.logo.visible or m.logo.loadStatus <> "ready"
end sub

sub showHome(target as string)
    m.mode = target
    m.drawer.visible = false
    m.hero.visible = true
    m.shelves.visible = true
    m.source.visible = false
    m.hero.translation = [120, 66]
    m.scrim.uri = "pkg:/images/home.png"
    if target = "rows"
        m.rows.jumpToRowItem = m.selection
        m.rows.setFocus(true)
    else
        m.hero.setFocus(true)
        if m.selection[0] <> 0
            m.selection = [0, 0]
            m.rows.jumpToRowItem = m.selection
        end if
    end if
    refreshHome()
end sub

sub refreshHome()
    rowIndex = m.selection[0]
    section = m.catalog.rows[rowIndex]
    m.heading.text = section.title
    m.counter.text = (m.selection[1] + 1).toStr() + " / " + section.items.count().toStr()
    m.nextRow.visible = rowIndex + 1 < m.catalog.rows.count()
    m.peek.visible = rowIndex = 0
    if m.nextRow.visible then m.nextRow.text = m.catalog.rows[rowIndex + 1].title
    m.nextRow.translation = [120, 940]
    if rowIndex = 0 then m.nextRow.translation = [120, 858]
    m.dots.visible = m.mode = "hero"
    m.border.visible = m.mode = "rows"
    m.verb.text = "Ver título"
    if m.mode = "hero"
        showTitle(m.catalog.featured[m.feature])
        m.button.blendColor = m.theme.action
        m.verb.color = m.theme.NV_C_GLASS_BG
        for index = 0 to m.dots.getChildCount() - 1
            dot = m.dots.getChild(index)
            dot.blendColor = m.theme.NV_C_GLASS_FG_55
            if index = m.feature then dot.blendColor = m.global.accent
        end for
    else
        showTitle(selectedSlug())
        m.button.blendColor = m.theme.panel
        m.verb.color = m.theme.NV_C_GLASS_FG
        if rowIndex = 0 then m.verb.text = "Continuar"
    end if
end sub

sub showDetails(slug as string)
    m.origin = m.mode
    m.mode = "details"
    m.detail = slug
    m.shelves.visible = false
    m.border.visible = false
    m.source.visible = true
    m.hero.translation = [120, 320]
    m.scrim.uri = "pkg:/images/detail.png"
    showTitle(slug)
    m.button.blendColor = m.theme.action
    m.verb.color = m.theme.NV_C_GLASS_BG
    m.verb.text = "Assistir"
    if m.catalog.items[slug].position > 0 then m.verb.text = "Continuar"
    m.hero.setFocus(true)
end sub

sub createMenu()
    m.options = ["Início"]
    for each section in m.catalog.rows
        m.options.push(section.title)
    end for
    m.options.push("")
    m.options.push("")
    m.labels = []
    for index = 0 to m.options.count() - 1
        label = m.entries.createChild("Label")
        label.translation = [24, index * 64]
        label.width = 348
        label.height = 60
        label.vertAlign = "center"
        applyText(label, m.theme.NV_TXT_LABEL_SIZE, m.theme.NV_TXT_LABEL_WEIGHT, m.theme.NV_C_GLASS_FG)
        m.labels.push(label)
    end for
end sub

sub openMenu()
    m.beforeMenu = m.mode
    m.menuIndex = 0
    if m.mode = "rows" then m.menuIndex = m.selection[0] + 1
    m.mode = "menu"
    m.hero.visible = false
    m.shelves.visible = false
    m.scrim.uri = "pkg:/images/detail.png"
    m.drawer.visible = true
    m.drawer.setFocus(true)
    paintMenu()
end sub

sub paintMenu()
    m.options[m.options.count() - 2] = "Destaque · " + m.theme.accentNames[m.accentIndex]
    movement = "Normal"
    if m.global.reduced then movement = "Reduzido"
    m.options[m.options.count() - 1] = "Movimento · " + movement
    m.cursor.translation = [0, m.menuIndex * 64]
    for index = 0 to m.options.count() - 1
        m.labels[index].text = m.options[index]
        m.labels[index].color = m.theme.NV_C_GLASS_FG
        if index = m.menuIndex then m.labels[index].color = m.theme.NV_C_GLASS_BG
    end for
end sub

sub menuKey(key as string)
    if key = "back" or key = "right" or key = "options"
        showHome(m.beforeMenu)
        return
    end if
    if key = "up" and m.menuIndex > 0 then m.menuIndex--
    if key = "down" and m.menuIndex < m.options.count() - 1 then m.menuIndex++
    if key = "OK"
        if m.menuIndex = 0
            showHome("hero")
            return
        else if m.menuIndex <= m.catalog.rows.count()
            m.selection = [m.menuIndex - 1, 0]
            showHome("rows")
            return
        else if m.menuIndex = m.options.count() - 2
            m.accentIndex = (m.accentIndex + 1) mod m.theme.accents.count()
            m.global.accent = m.theme.accents[m.accentIndex]
        else
            m.global.reduced = not m.global.reduced
        end if
    end if
    paintMenu()
end sub

function onKeyEvent(key as string, press as boolean) as boolean
    if not press then return false
    if m.mode = "video"
        if key <> "back" then return false
        leaveVideo(false)
        return true
    end if
    if m.exiting and key = "back"
        m.top.exitRequested = true
        return true
    end if
    hideNotice()
    if m.mode = "menu"
        menuKey(key)
    else if m.mode = "details"
        if key = "back" then showHome(m.origin)
        if key = "OK" or key = "play" then playSample(m.detail)
    else if key = "options"
        openMenu()
    else if m.mode = "rows"
        if key = "back" or (key = "up" and m.selection[0] = 0)
            showHome("hero")
        else if key = "left" and m.selection[1] = 0
            openMenu()
        else
            return false
        end if
    else if key = "back"
        m.exiting = true
        showNotice("Voltar de novo para sair")
    else if key = "down"
        showHome("rows")
    else if key = "OK"
        showDetails(m.catalog.featured[m.feature])
    else if key = "left" and m.feature = 0
        openMenu()
    else if key = "left" or key = "right"
        if key = "left" then m.feature--
        if key = "right" and m.feature < m.catalog.featured.count() - 1 then m.feature++
        refreshHome()
    else
        return false
    end if
    return true
end function
