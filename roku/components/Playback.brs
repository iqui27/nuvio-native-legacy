sub playSample(slug as string)
    item = m.catalog.items[slug]
    stream = CreateObject("roSGNode", "ContentNode")
    stream.title = item.title + " · Amostra de teste"
    stream.url = m.catalog.url
    if item.url <> invalid then stream.url = item.url
    stream.streamFormat = "hls"
    stream.httpCertificatesFile = "common:/certs/ca-bundle.crt"
    stream.length = m.catalog.duration
    stream.playStart = item.position
    m.beforeVideo = m.mode
    m.mode = "video"
    m.playing = slug
    m.started = false
    m.page.visible = false
    m.video.content = stream
    m.loading.visible = true
    m.video.visible = true
    m.video.setFocus(true)
    m.bufferTimer.control = "start"
    m.video.control = "play"
end sub

sub onVideoState()
    if m.mode <> "video" then return
    state = m.video.state
    if state = "playing" or state = "paused"
        m.started = true
        m.loading.visible = false
        m.bufferTimer.control = "stop"
    else if state = "buffering"
        m.bufferTimer.control = "start"
    else if state = "error"
        print "Nuvio Video error "; m.video.errorCode
        leaveVideo(true)
    else if state = "finished" or state = "stopped"
        leaveVideo(false)
    end if
end sub

sub onBufferTimeout()
    if m.mode = "video" then leaveVideo(true)
end sub

sub leaveVideo(failed as boolean)
    m.mode = m.beforeVideo
    m.bufferTimer.control = "stop"
    position = int(m.video.position)
    if m.video.state = "finished"
        savePosition(0)
    else if m.started and position > 0 and position < m.catalog.duration
        savePosition(position)
    end if
    m.video.control = "stop"
    m.loading.visible = false
    m.video.visible = false
    m.video.content = invalid
    m.page.visible = true
    if m.mode = "details"
        m.verb.text = "Assistir"
        if m.catalog.items[m.detail].position > 0 then m.verb.text = "Continuar"
        m.hero.setFocus(true)
    else
        showHome("rows")
    end if
    if failed then showNotice("Vídeo indisponível. OK para tentar de novo.")
end sub

sub savePosition(position as integer)
    m.catalog.items[m.playing].position = position
    row = m.rows.content.getChild(0)
    for index = 0 to row.getChildCount() - 1
        card = row.getChild(index)
        if card.id = m.playing
            card.playStart = position
            return
        end if
    end for
end sub
