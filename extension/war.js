// WhatsAppWeb-Blood: privacy blur + camera background blur for WhatsApp Web.
// Loaded as a content script (world MAIN) into the WhatsAppWeb-Blood window only. ASCII only.
(() => {
  "use strict";
  if (window.top !== window) return; // the native host injects into every frame
  const KEY = "war-settings";
  const CLS = {
    contactNames: "war-hide-contact-names",
    contactPhotos: "war-hide-contact-photos",
    media: "war-hide-media",
    messagePreview: "war-hide-message-preview",
    inChatMessages: "war-hide-inchat-messages"
  };
  const LABEL = {
    contactNames: "Blur contact names",
    contactPhotos: "Blur contact photos",
    media: "Blur images and videos",
    messagePreview: "Blur message previews",
    inChatMessages: "Blur messages in the open chat",
    blurBg: "Blur camera background (when a call starts)"
  };
  let cur = {};
  try { cur = JSON.parse(localStorage.getItem(KEY) || "{}") || {}; } catch (_) { cur = {}; }
  window.__war_cfg = cur;
  const save = () => { try { localStorage.setItem(KEY, JSON.stringify(cur)); } catch (_) {} };

  const css = `
    html.war-hide-contact-names #pane-side [data-testid="cell-frame-title"],
    html.war-hide-contact-names header [data-testid="conversation-info-header"] span[dir="auto"][title] { filter: blur(7px) !important; }
    html.war-hide-contact-photos #pane-side [data-testid="cell-frame-avatar"],
    html.war-hide-contact-photos #pane-side [data-testid="avatar"],
    html.war-hide-contact-photos #pane-side img:not([class*="emoji"]),
    html.war-hide-contact-photos #pane-side [data-icon^="default-"],
    html.war-hide-contact-photos #main header img:not([class*="emoji"]),
    html.war-hide-contact-photos #main header [data-icon^="default-"] { filter: blur(9px) !important; }
    html.war-hide-media [data-testid="msg-container"] img,
    html.war-hide-media [data-testid="msg-container"] video,
    html.war-hide-media [data-testid="media-viewer"],
    html.war-hide-media [data-testid="document-thumb"] { filter: blur(12px) !important; }
    html.war-hide-message-preview #pane-side [data-testid="cell-frame-secondary"] [dir="auto"],
    html.war-hide-message-preview #pane-side [data-testid="last-msg-status"] { filter: blur(7px) !important; }
    html.war-hide-inchat-messages [data-testid="msg-container"] .selectable-text { filter: blur(7px) !important; }
    html.war-hide-contact-names #pane-side [data-testid="cell-frame-title"]:hover,
    html.war-hide-contact-names header [data-testid="conversation-info-header"] span[dir="auto"][title]:hover,
    html.war-hide-contact-photos #pane-side [data-testid="cell-frame-avatar"]:hover,
    html.war-hide-contact-photos #pane-side [data-testid="avatar"]:hover,
    html.war-hide-contact-photos #pane-side img:not([class*="emoji"]):hover,
    html.war-hide-contact-photos #pane-side [data-icon^="default-"]:hover,
    html.war-hide-contact-photos #main header img:not([class*="emoji"]):hover,
    html.war-hide-contact-photos #main header [data-icon^="default-"]:hover,
    html.war-hide-media [data-testid="msg-container"] img:hover,
    html.war-hide-media [data-testid="msg-container"] video:hover,
    html.war-hide-media [data-testid="media-viewer"]:hover,
    html.war-hide-media [data-testid="document-thumb"]:hover,
    html.war-hide-message-preview #pane-side [data-testid="cell-frame-secondary"] [dir="auto"]:hover,
    html.war-hide-message-preview #pane-side [data-testid="last-msg-status"]:hover,
    html.war-hide-inchat-messages [data-testid="msg-container"] .selectable-text:hover { filter: none !important; }
  `;

  function installCss() {
    try {
      const sheet = new CSSStyleSheet();
      sheet.replaceSync(css);
      document.adoptedStyleSheets = [...document.adoptedStyleSheets, sheet];
    } catch (_) {
      const style = document.createElement("style");
      style.textContent = css;
      (document.head || document.documentElement).append(style);
    }
  }
  function apply() {
    const root = document.documentElement;
    if (!root) return;
    for (const [key, cls] of Object.entries(CLS)) root.classList.toggle(cls, !!cur[key]);
  }

  // Own camera: blurred through a canvas only when the setting is on as the camera starts (a plain camera costs nothing).
  const blurOn = () => !!cur.blurBg;
  try {
    const md = navigator.mediaDevices;
    const gum = md && md.getUserMedia && md.getUserMedia.bind(md);
    if (gum) {
      md.getUserMedia = async (...a) => {
        let st = await gum(...a);
        try { if (st.getVideoTracks().length && blurOn()) st = blurStream(st); } catch (_) {}
        return st;
      };
    }
  } catch (_) {}

  // Background blur: not person segmentation. The picture is blurred except a soft oval in the middle,
  // which is where a face usually is. Wraps the camera at getUserMedia time; the flag is read per frame.
  function blurStream(src) {
    const vt = src.getVideoTracks()[0];
    const set = vt.getSettings();
    const w = set.width || 640, h = set.height || 480;
    const vid = document.createElement("video");
    vid.muted = true; vid.playsInline = true;
    vid.srcObject = new MediaStream([vt]);
    vid.play().catch(() => {});
    const cv = document.createElement("canvas"); cv.width = w; cv.height = h;
    const ctx = cv.getContext("2d");
    const mask = document.createElement("canvas"); mask.width = w; mask.height = h;
    const mx = mask.getContext("2d");
    let running = true;
    const draw = () => {
      if (!running) return;
      if (vid.readyState >= 2) {
        if (blurOn()) {
          ctx.filter = "blur(10px)";
          ctx.drawImage(vid, 0, 0, w, h);
          ctx.filter = "none";
          mx.globalCompositeOperation = "source-over";
          mx.clearRect(0, 0, w, h);
          mx.drawImage(vid, 0, 0, w, h);
          mx.globalCompositeOperation = "destination-in";
          mx.save();
          mx.translate(w / 2, h * 0.5);
          mx.scale(w * 0.34, h * 0.52);
          const g = mx.createRadialGradient(0, 0, 0.6, 0, 0, 1);
          g.addColorStop(0, "rgba(0,0,0,1)");
          g.addColorStop(1, "rgba(0,0,0,0)");
          mx.fillStyle = g;
          mx.fillRect(-1, -1, 2, 2);
          mx.restore();
          ctx.drawImage(mask, 0, 0);
        } else {
          ctx.drawImage(vid, 0, 0, w, h);
        }
      }
      if (vid.requestVideoFrameCallback) vid.requestVideoFrameCallback(draw); else setTimeout(draw, 33);
    };
    draw();
    const out = new MediaStream([...cv.captureStream(30).getVideoTracks(), ...src.getAudioTracks()]);
    const ot = out.getVideoTracks()[0];
    const stop = ot.stop.bind(ot);
    ot.stop = () => { running = false; vt.stop(); stop(); };
    vt.addEventListener("ended", () => { running = false; });
    return out;
  }

  // Settings panel: a small gear at the bottom left.
  function panel() {
    if (document.getElementById("war-gear") || !document.body) return;
    const gear = document.createElement("button");
    gear.id = "war-gear";
    gear.textContent = "\u2699";
    gear.title = "Privacy settings";
    gear.style.cssText = "position:fixed;left:76px;top:4px;width:22px;height:22px;z-index:2147483647;border:0;border-radius:11px;background:rgba(0,0,0,.45);color:#fff;font-size:13px;line-height:22px;cursor:pointer;padding:0;opacity:.6;";
    gear.onmouseenter = () => { gear.style.opacity = "1"; };
    gear.onmouseleave = () => { gear.style.opacity = ".6"; };
    const box = document.createElement("div");
    box.id = "war-panel";
    box.style.cssText = "max-height:80vh;overflow:auto;position:fixed;left:76px;top:30px;z-index:2147483647;display:none;padding:10px 12px;border-radius:10px;background:#202c33;color:#e9edef;font:13px/1.9 Segoe UI,sans-serif;box-shadow:0 4px 18px rgba(0,0,0,.5);";
    for (const k of Object.keys(LABEL)) {
      const row = document.createElement("label");
      row.style.cssText = "display:block;cursor:pointer;white-space:nowrap;";
      const cb = document.createElement("input");
      cb.type = "checkbox"; cb.checked = !!cur[k]; cb.style.marginRight = "8px";
      cb.onchange = () => { cur[k] = cb.checked; save(); apply(); };
      row.append(cb, document.createTextNode(LABEL[k]));
      box.append(row);
    }
    // App menu (Windows): accounts, reload, update, about. These open whatsappweb-blood: links handled by the program.
    const W = window.__WAR || {};
    const link = (text, href) => {
      const a = document.createElement("a");
      a.textContent = text; a.href = href;
      a.style.cssText = "display:block;color:#53bdeb;text-decoration:none;cursor:pointer;white-space:nowrap;";
      a.onmouseenter = () => { a.style.textDecoration = "underline"; };
      a.onmouseleave = () => { a.style.textDecoration = "none"; };
      return a;
    };
    const head = t => {
      const h = document.createElement("div");
      h.textContent = t; h.style.cssText = "margin-top:6px;font-weight:600;color:#8696a0;white-space:nowrap;";
      return h;
    };
    box.append(head("Window"));
    const rl = link("Reload", "#"); rl.onclick = e => { e.preventDefault(); location.reload(); };
    box.append(rl);
    if (W.protocol) {
      box.append(head("Calls"));
      const trow = document.createElement("label");
      trow.style.cssText = "display:block;cursor:pointer;white-space:nowrap;";
      const tcb = document.createElement("input");
      tcb.type = "checkbox"; tcb.checked = !!W.calltop; tcb.style.marginRight = "8px";
      tcb.onchange = () => { location.href = "whatsappweb-blood:top/" + (tcb.checked ? "on" : "off"); };
      trow.append(tcb, document.createTextNode("Call window always on top"));
      box.append(trow);
      const frow = document.createElement("label");
      frow.style.cssText = "display:block;cursor:pointer;white-space:nowrap;";
      const fcb = document.createElement("input");
      fcb.type = "checkbox"; fcb.checked = !!W.callframe; fcb.style.marginRight = "8px";
      fcb.onchange = () => { location.href = "whatsappweb-blood:frame/" + (fcb.checked ? "on" : "off"); };
      frow.append(fcb, document.createTextNode("Frameless call window (drag the top strip)"));
      box.append(frow);
      const drow = document.createElement("label");
      drow.style.cssText = "display:block;cursor:pointer;white-space:nowrap;";
      const dcb = document.createElement("input");
      dcb.type = "checkbox"; dcb.checked = !!W.calldock; dcb.style.marginRight = "8px";
      dcb.onchange = () => { location.href = "whatsappweb-blood:dock/" + (dcb.checked ? "on" : "off"); };
      drow.append(dcb, document.createTextNode("Slide call window to the side"));
      box.append(drow);
      box.append(head("Accounts"));
      for (const n of (W.accounts || [])) {
        if (n === W.profile) { const t = document.createElement("div"); t.textContent = n + " (this window)"; t.style.whiteSpace = "nowrap"; box.append(t); }
        else box.append(link("Open " + n, "whatsappweb-blood:account/" + encodeURIComponent(n)));
      }
      box.append(link("Add account", "whatsappweb-blood:add"));
      box.append(link("Open accounts folder", "whatsappweb-blood:folder"));
      box.append(head("Help"));
      box.append(link("About / version" + (W.version ? " (" + W.version + ")" : ""), "whatsappweb-blood:about"));
      box.append(link("Check version and update now", "whatsappweb-blood:update"));
    }
    if (window.opener && W.native && !document.getElementById("war-drag")) {
      const d = document.createElement("div");
      d.id = "war-drag";
      d.style.cssText = "position:fixed;top:0;left:0;right:0;height:28px;z-index:2147483646;-webkit-app-region:drag;app-region:drag;";
      document.body.append(d);
      gear.style.cssText += "-webkit-app-region:no-drag;app-region:no-drag;";
      box.style.cssText += "-webkit-app-region:no-drag;app-region:no-drag;";
    }
    if (window.opener) {
      // Call window: same corner, clear of the call controls at the bottom.
      gear.style.left = "6px"; box.style.left = "6px";
    }
    gear.onclick = () => { box.style.display = box.style.display === "none" ? "block" : "none"; };
    document.body.append(box, gear);
  }

  // The app window takes its taskbar and title-bar icon from the page icon: use our logo.
  const ICON = "data:image/png;base64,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";
  function logo() {
    const head = document.head || document.documentElement;
    // WhatsApp swaps its own icon in (unread badge etc.): drop every icon that is not ours and keep ours last.
    document.querySelectorAll("link[rel~='icon']:not([data-war]), link[rel='shortcut icon']:not([data-war])").forEach(e => e.remove());
    let l = document.querySelector("link[data-war]");
    if (!l) {
      l = document.createElement("link");
      l.rel = "icon"; l.type = "image/png"; l.href = ICON; l.setAttribute("data-war", "1");
      head.append(l);
    }
  }

  installCss();
  apply();
  document.addEventListener("DOMContentLoaded", () => {
    apply();
    new MutationObserver(apply).observe(document.documentElement, { attributes: true, attributeFilter: ["class"] });
  }, { once: true });
  setInterval(() => { panel(); if (!(window.__WAR && window.__WAR.native)) logo(); }, 800);
})();
