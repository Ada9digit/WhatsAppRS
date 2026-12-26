// WhatsAppWeb-Blood: privacy blur + camera background blur for WhatsApp Web.
// Loaded as a content script (world MAIN) into the WhatsAppWeb-Blood window only. ASCII only.
(() => {
  "use strict";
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
    blurBg: "Blur camera background (new calls)"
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

  // Own camera: blur the background when the setting is on at the time the camera starts.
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
    gear.style.cssText = "position:fixed;left:6px;bottom:6px;width:28px;height:28px;z-index:2147483647;border:0;border-radius:14px;background:rgba(0,0,0,.45);color:#fff;font-size:16px;line-height:28px;cursor:pointer;padding:0;opacity:.5;";
    gear.onmouseenter = () => { gear.style.opacity = "1"; };
    gear.onmouseleave = () => { gear.style.opacity = ".5"; };
    const box = document.createElement("div");
    box.id = "war-panel";
    box.style.cssText = "position:fixed;left:6px;bottom:40px;z-index:2147483647;display:none;padding:10px 12px;border-radius:10px;background:#202c33;color:#e9edef;font:13px/1.9 Segoe UI,sans-serif;box-shadow:0 4px 18px rgba(0,0,0,.5);";
    for (const k of Object.keys(LABEL)) {
      const row = document.createElement("label");
      row.style.cssText = "display:block;cursor:pointer;white-space:nowrap;";
      const cb = document.createElement("input");
      cb.type = "checkbox"; cb.checked = !!cur[k]; cb.style.marginRight = "8px";
      cb.onchange = () => { cur[k] = cb.checked; save(); apply(); };
      row.append(cb, document.createTextNode(LABEL[k]));
      box.append(row);
    }
    gear.onclick = () => { box.style.display = box.style.display === "none" ? "block" : "none"; };
    document.body.append(box, gear);
  }

  installCss();
  apply();
  document.addEventListener("DOMContentLoaded", () => {
    apply();
    new MutationObserver(apply).observe(document.documentElement, { attributes: true, attributeFilter: ["class"] });
  }, { once: true });
  setInterval(panel, 800);
})();
