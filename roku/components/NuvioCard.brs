sub init()
    for each name in ["body", "surface", "fallback", "art", "resume", "title", "track", "progress", "badge", "remaining", "ring"]
        m[name] = m.top.findNode(name)
    end for
    theme = m.global.cardTheme
    applyText(m.fallback, theme.size, theme.weight, theme.text)
    applyText(m.title, theme.size, theme.weight, theme.text)
    applyText(m.remaining, theme.captionSize, theme.captionWeight, theme.text)
    m.surface.blendColor = theme.surface
    m.badge.blendColor = theme.panel
    m.track.color = theme.track
    m.progress.color = theme.text
    m.zoom = theme.zoom
    m.global.observeFieldScoped("accent", "paintFocus")
    m.global.observeFieldScoped("reduced", "paintFocus")
end sub

sub showItem()
    item = m.top.itemContent
    if item = invalid then return
    wide = item.wide
    shape = "portrait"
    width = 212
    height = 322
    if wide
        shape = "wide"
        width = 396
        height = 222
    end if
    m.body.scaleRotateCenter = [width / 2, height / 2]
    m.surface.width = width
    m.surface.height = height
    m.surface.uri = "pkg:/images/" + shape + ".png"
    m.ring.width = width
    m.ring.height = height
    m.ring.uri = "pkg:/images/" + shape + "-ring.png"
    m.fallback.width = width - 24
    m.fallback.height = height
    m.fallback.text = item.title
    m.fallback.visible = not wide
    m.art.width = width
    m.art.height = height
    m.art.uri = item.hdPosterUrl
    m.art.visible = item.hdPosterUrl <> ""
    if m.observed <> invalid
        m.observed.unobserveFieldScoped("playStart")
        m.observed = invalid
    end if
    m.resume.visible = wide
    if wide
        m.title.text = item.title
        m.observed = item
        item.observeFieldScoped("playStart", "paintProgress")
        paintProgress()
    end if
    paintFocus()
end sub

sub paintProgress()
    item = m.top.itemContent
    m.progress.width = 360 * item.playStart / item.length
    minutes = int((item.length - item.playStart + 59) / 60)
    m.remaining.text = minutes.toStr() + " min restantes"
    if minutes = 1 then m.remaining.text = "1 min restante"
    if item.playStart = 0 then m.remaining.text = "Rever"
end sub

sub paintFocus()
    if m.body = invalid then return
    focused = m.top.itemHasFocus and m.top.rowListHasFocus
    scale = 1.0
    if m.top.rowListHasFocus and m.top.rowHasFocus and not m.global.reduced
        scale = 1 + (m.zoom - 1) * m.top.focusPercent
        if focused then scale = m.zoom
    end if
    m.body.scale = [scale, scale]
    m.ring.blendColor = m.global.accent
    m.ring.visible = focused
end sub
