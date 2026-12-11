#include "SurgeUI/LayoutHtml.h"
#include "SurgeUI/HIG.h"

namespace surge
{
namespace
{
    /** CSS colour. toDisplayString(false) drops the '#', and a CSS variable
        without it is silently invalid: every colour fell back to black, which
        is why the page looked empty. */
    juce::String hexColour (juce::Colour c)
    {
        const auto hex = c.toDisplayString (false);
        return hex.startsWithChar ('#') ? hex : "#" + hex;
    }

    juce::String esc (const juce::String& s)
    {
        return s.replaceCharacter ('&', ' ')
                .replace ("<", "&lt;")
                .replace (">", "&gt;")
                .replace ("\"", "&quot;");
    }

    /** JSON string literal, safe for embedding in the script. */
    juce::String jsStr (const juce::String& s)
    {
        return juce::JSON::toString (juce::var (s));
    }

    int minSizeFor (const juce::String& kind)
    {
        if (kind == "knob")  return Grid::px (6);
        if (kind == "label") return Grid::cell * 2;
        return Grid::px (2);
    }
}

// -----------------------------------------------------------------------------
//  Page
// -----------------------------------------------------------------------------
namespace
{
/** A font family name as a valid CSS value. Unquoted, "DejaVu Sans" is
    parsed as the keyword list "DejaVu" Sans and silently falls back. */
juce::String cssFont (const juce::String& family)
{
    if (family.isEmpty()) return "sans-serif";
    return "\"" + family.replace ("\"", "") + "\"";
}
}

juce::String LayoutHtml::build (const std::vector<LayoutHtmlItem>& items,
                                juce::Rectangle<int> window,
                                const Theme& theme,
                                const juce::String& title)
{
    const int W = juce::jmax (320, window.getWidth());
    const int H = juce::jmax (240, window.getHeight());

    juce::String css;
    css << ":root{"
        << "--bg:" << hexColour (theme.bg) << ";"
        << "--panel:" << hexColour (theme.panel) << ";"
        << "--panelHi:" << hexColour (theme.panelHi) << ";"
        << "--stroke:" << hexColour (theme.stroke) << ";"
        << "--text:" << hexColour (theme.text) << ";"
        << "--dim:" << hexColour (theme.textDim) << ";"
        << "--brass:" << hexColour (theme.trem) << ";"
        << "--metalHi:" << hexColour (theme.metalHi) << ";"
        << "--glass:" << hexColour (theme.glass) << ";"
        << "--fontTitle:" << cssFont (theme.fontTitle) << ";"
        << "--fontBody:" << cssFont (theme.fontBody) << ";"
        << "}\n";

    juce::String body;

    // Plates are built in their own buffer: on the page they sit UNDER the
    // window, in frames of their own, not over the plugin. Their coordinates
    // stay local — the same as in the application, where a plate is centred.
    juce::String cardBody;

    for (const auto& it : items)
    {
        const auto kind = it.kind.isEmpty() ? juce::String ("block") : it.kind;
        const auto caption = it.text.isNotEmpty() ? it.text
                            : it.caption.isNotEmpty() ? it.caption
                            : it.name;

        const int fs = it.fontSize > 0.0f ? juce::roundToInt (it.fontSize) : 0;

        // Geometry belongs IN the markup. Earlier it was only kept in a
        // JS array that was built but never applied, so every element opened
        // at 0,0 and the page looked empty.
        const auto r = it.fallback;

        body << "    <div class=\"el\" data-kind=\"" << esc (kind) << "\" data-name=\""
             << esc (it.name) << "\" data-label=\"" << esc (caption) << "\""
             << " data-x=\"" << r.getX() << "\" data-y=\"" << r.getY() << "\""
             << " data-w=\"" << juce::jmax (Grid::cell, r.getWidth()) << "\""
             << " data-h=\"" << juce::jmax (Grid::cell, r.getHeight()) << "\""
             << (fs > 0 ? " data-fontsize=\"" + juce::String (fs) + "\"" : juce::String())
             << (it.resizable ? "" : " data-fixed=\"1\"")
             << " style=\"left:" << r.getX() << "px;top:" << r.getY() << "px;"
             << "width:" << juce::jmax (Grid::cell, r.getWidth()) << "px;"
             << "height:" << juce::jmax (Grid::cell, r.getHeight()) << "px\">";

        // What is drawn inside: not just a frame with a name, but the parts
        // of the real control, so the page reads as the plugin does.
        //
        // The badge shows the ELEMENT NAME, never its text: printing the
        // caption twice is what put "Autophony Autophony" in the header.
        // A label carries its own text, so a name badge would print it twice.
        // The same goes for a header block: its caption IS the title.
        const bool showsCaption = (kind == "row" || kind == "scale"
                                   || kind == "toggle" || kind == "buttons");
        // A name badge is an editor affordance: the plugin never draws one,
        // so the page kept showing "KNOB.MIX" where the plugin shows a knob.
        // The name stays in data-name, which is what selecting needs.
        const bool showsTag = false;
        if (showsTag && kind != "label")
            body << "<span class=\"tag\">" << esc (it.name) << "</span>";

        if (kind == "knob")
            body << "<div class=\"cap\">" << esc (caption) << "</div>";
        else if (kind == "label")
            body << "<span class=\"txt\">" << esc (caption) << "</span>";
        else if (kind == "tab")
            body << "<div class=\"tabs\"></div>";
        else if (kind == "bar" || it.name.startsWith ("presets"))
            // Preset strip: name with arrows. The plugin has no SAVE/VST3 on
            // the strip (those live on the preset plate), so the page shows
            // the strip only when the layout does not ask for the buttons.
            body << "<div class=\"rowbar\"><i>&lsaquo;</i><b>" << esc (caption)
                 << "</b><i>&rsaquo;</i><em class=\"chev\"></em></div>";
        else if (kind == "row")       // a labelled control line (a slider)
        {
            // The plugin draws a horizontal slider with a value box on the
            // right (LinearHorizontal + TextBoxRight). A bare track looked
            // like nothing at all, so the box is drawn here too.
            body << "<div class=\"rowbar\"><b>" << esc (caption) << "</b>"
                 << "<span class=\"sl\"><em></em></span>"
                 << "<u class=\"val\"></u></div>";
        }
        else if (kind == "scale")     // harmonic ruler with ticks and a needle
        {
            body << "<div class=\"ruler\">";
            for (int t = 1; t <= 8; ++t)
                body << "<span data-n=\"" << t << "&times;\" style=\"left:" << (100.0 * (t - 1) / 7.0)
                     << "%\"></span>";
            body << "<em style=\"left:34%\"></em>";
            if (caption.isNotEmpty())
                body << "<div class=\"reading\">" << esc (caption) << "</div>";
            body << "</div>";
        }
        else if (kind == "toggle")    // two-state switch, like GATE / FREEZE
            body << "<div class=\"switch\"><s>GATE</s><s class=\"on\">FREEZE</s></div>";
        else if (kind == "buttons")   // a run of pill buttons
            body << "<div class=\"pills\"><s>" << esc (caption) << "</s></div>";
        else if (kind == "pedal")     // foot switch, drawn, not an image
            body << "<div class=\"pedalart\"><b></b></div>";
        else if (kind == "panel")     // the body fill behind everything
            body << "<div class=\"panelbody\"></div>";
        else if (kind == "card")      // an overlay card, drawn as its frame
            cardBody << "<div class=\"cardbody\"><span class=\"cardtitle\">"
                     << esc (caption) << "</span></div>";
        else if (kind == "block" && it.name == "header")
        {
            // The title strip with its action buttons, as SurgeHeader draws
            // them: buttons are HIG::buttonSize (40) with buttonGap (8),
            // inset buttonInsetY from the top, counted from the right edge.
            const int bw = HIG::buttonSize, bh = HIG::buttonSize;
            const int y  = HIG::buttonInsetY;
            const int right = r.getRight() - HIG::headerPadding;
            body << "<div class=\"hdrsub\"></div>";
            body << "<div class=\"hdrbtns\">";
            // Settings and Help are the two the plugin registers.
            body << "<b style=\"right:" << (right - bw) << "px;top:" << y
                 << "px;width:" << bw << "px;height:" << bh << "px\">?</b>";
            body << "<b style=\"right:" << (right - bw * 2 - HIG::buttonGap) << "px;top:" << y
                 << "px;width:" << bw << "px;height:" << bh << "px\">&#9881;</b>";
            body << "</div>";
        }

        // Plate elements live INSIDE the plate's frame: they are positioned
        // relative to the card, not the window. Otherwise on the page they would
        // run over the plugin window itself.
        const bool isCard = kind == "card";
        if (isCard) cardBody << "<div class=\"handle\"></div></div>\n";
        else        body     << "<div class=\"handle\"></div></div>\n";
    }

    juce::String html;
    html << "<!DOCTYPE html>\n<html lang=\"ru\">\n<head>\n<meta charset=\"utf-8\">\n"
         << "<title>" << esc (title) << " — layout</title>\n<style>\n"
         << css
         << R"CSS(
  *{box-sizing:border-box}
  html,body{margin:0;background:#0a0a0a;color:var(--text);
    font-family:var(--fontBody),sans-serif}
  #page{display:flex;gap:16px;padding:16px;align-items:flex-start}

  #stage{position:relative;flex:none;background:#060606;
    box-shadow:0 0 0 1px var(--stroke);}
  #plugin{position:relative;width:100%;height:100%;background:var(--bg);
    overflow:hidden;user-select:none}
  /* Grid: 1-cell lines faint, every 4th cell brighter, so the 8 px raster is
     readable while dragging. It never takes the mouse. */
  /* Grid: very faint, and painted ABOVE the panel and block fills. It used to
     sit at z-index 0 under an opaque panel, so the raster vanished behind
     every block. Faint enough not to compete with the controls. */
  #grid{position:absolute;inset:0;pointer-events:none;z-index:30;
    background-image:
      linear-gradient(to right,rgba(255,255,255,.030) 1px,transparent 1px),
      linear-gradient(to bottom,rgba(255,255,255,.030) 1px,transparent 1px),
      linear-gradient(to right,rgba(185,160,106,.075) 1px,transparent 1px),
      linear-gradient(to bottom,rgba(185,160,106,.075) 1px,transparent 1px);
    background-size:8px 8px,8px 8px,32px 32px,32px 32px}
  body.nogrid #grid{display:none}
  #winsize{position:absolute;right:-1px;bottom:-1px;width:18px;height:18px;
    cursor:nwse-resize;background:var(--brass);opacity:.9;
    clip-path:polygon(100% 0,100% 100%,0 100%);z-index:50}

  /* Blocks are the working surface: a solid panel fill and a readable
     border, so a designer sees the shape being built, not an empty page. */
  .el{position:absolute;z-index:1;border:1px solid rgba(185,160,106,.9);
    border-radius:6px;background:#232120;cursor:grab;
    box-shadow:0 1px 3px rgba(0,0,0,.45);overflow:visible}
  .el:hover{border-color:var(--brass)}
  .el>.tag{background:var(--panel)}
  /* Size readout while an element is selected: the number the layout file
     will carry, in pixels and cells. */
  .el.sel::before{content:attr(data-size);position:absolute;right:0;bottom:-15px;
    font-size:9px;color:var(--brass);white-space:nowrap;pointer-events:none}
  .el.sel{border:1px solid var(--brass);background:rgba(185,160,106,.07);
    z-index:40}
  .el.hidden{opacity:.25}
  .el>.handle{position:absolute;right:-5px;bottom:-5px;width:11px;height:11px;
    background:var(--brass);border-radius:2px;cursor:nwse-resize;
    display:none;z-index:45}
  .el.sel>.handle{display:block}
  /* The block's own name, readable at a glance: big enough to identify the
     element without zooming, bright enough on the panel fill. */
  .el>.tag{position:absolute;left:10px;top:8px;padding:2px 8px;
    background:rgba(0,0,0,.45);border:1px solid rgba(185,160,106,.45);
    border-radius:4px;font-size:12px;letter-spacing:.08em;text-transform:uppercase;
    color:#e8dcc0;pointer-events:none;white-space:nowrap;font-weight:600}

  /* The plugin draws the knob as a circle of min(w, h) centred in its rect
     (AnimatedKnob::paint). A 50% border-radius stretched the div into an
     ellipse, so the page never matched the compiled look. */
  .el[data-kind="knob"]{border-radius:0;background:transparent;border:none;
    box-shadow:none}
  .el[data-kind="knob"]::before{content:"";position:absolute;
    left:50%;top:50%;transform:translate(-50%,-50%);
    width:min(100%,100cqh);height:min(100%,100cqw);
    border-radius:50%;
    background:radial-gradient(circle at 35% 28%,#6c665d,#3a3733 45%,#161514);
    border:2px solid #cfc4ae;
    box-shadow:0 2px 8px rgba(0,0,0,.6), inset 0 -2px 6px rgba(0,0,0,.7)}
  .el[data-kind="knob"].sel::before{border-color:var(--brass)}
  .el[data-kind="knob"]:after{content:"";position:absolute;left:50%;top:50%;
    width:3px;height:26%;background:var(--brass);
    transform-origin:50% 100%;transform:translate(-50%,-100%) rotate(24deg);
    opacity:1;border-radius:2px;z-index:2}
  .el[data-kind="knob"]>.cap{position:absolute;left:50%;bottom:-16px;
    transform:translateX(-50%);font-size:10px;letter-spacing:.1em;
    color:#f0e7d5;white-space:nowrap;pointer-events:none;
    text-shadow:0 1px 3px #000}

  .el[data-kind="label"]{border-color:transparent;background:transparent;
    display:flex;align-items:center}
  .el[data-kind="label"]{box-shadow:none;background:transparent}
  .el[data-kind="label"]>.txt{font-size:13px;color:#efe6d4;
    white-space:nowrap;pointer-events:none;text-shadow:0 1px 2px #000}
  .el[data-kind="label"].sel{border-color:rgba(185,160,106,.5)}

  .el[data-kind="tab"]{border:1px solid var(--stroke);background:var(--panel);
    border-radius:6px 6px 0 0}
  .el[data-kind="tab"]>.tabs{display:flex;gap:2px;padding:4px 6px 0;
    height:100%;align-items:flex-end}
  .el[data-kind="tab"]>.tabs>span{padding:3px 12px 5px;font-size:11px;
    background:var(--panelHi);border:1px solid var(--stroke);
    border-bottom:none;border-radius:5px 5px 0 0;color:var(--textDim);
    white-space:nowrap;pointer-events:none}
  .el[data-kind="tab"]>.tabs>span.on{background:var(--bg);color:var(--text)}

  .el[data-kind="panel"]{background:rgba(0,0,0,.18);border-radius:8px}

  /* Header action buttons, drawn as SurgeHeader paints them: a rounded
     panel with the glyph. They are part of the strip, not separate elements,
     because the plugin registers them with addAction and never lays them out
     from layout.json. */
  .el>.hdrbtns{position:absolute;inset:0;pointer-events:none}
  .el>.hdrbtns>b{position:absolute;display:flex;align-items:center;
    justify-content:center;background:#2b2925;border:1px solid #4a453c;
    border-radius:7px;color:var(--text);font-weight:400;font-size:16px;
    box-shadow:0 1px 2px rgba(0,0,0,.5)}
  .el>.hdrsub{position:absolute;left:26px;bottom:8px;font-size:11px;
    color:var(--dim);white-space:nowrap}

  /* The body fill the plugin paints behind every control (AutophonyEditor::
     paint). It was drawn in paint() and never existed as an element, so the
     page had no block behind the content. Transparent to the mouse: it is a
     backdrop and must not swallow clicks meant for the knobs. */
  .el[data-kind="panel"]{background:var(--panel);border:1px solid var(--stroke);
    border-radius:10px;box-shadow:none;pointer-events:none}
  /* An overlay card: the same frame CardOverlay paints, so its position and
     size can be designed on the page like any other element. Its own children
     are separate elements (card.<name>.<child>) and move inside it. */
  .el[data-kind="card"]{background:var(--panelHi);border:1px solid
    rgba(185,160,106,.35);border-radius:10px;
    box-shadow:0 10px 30px rgba(0,0,0,.55)}
  .el[data-kind="card"]>.cardbody{position:absolute;inset:14px 18px}
  .el[data-kind="card"]>.cardtitle{font-size:14px;color:var(--text);
    letter-spacing:.04em;pointer-events:none}
  /* The value box the plugin puts to the right of a LinearHorizontal slider
     (Slider::TextBoxRight). Without it the row looked like a bare line. */
  .el>.rowbar>u.val{width:56px;flex:none;height:18px;
    background:#0f0e0d;border:1px solid #4a453c;border-radius:3px}
  /* The preset strip keeps its drop-down arrow on the right, as on the panel. */
  .el>.rowbar>em.chev{width:10px;height:10px;flex:none;margin-left:6px;
    clip-path:polygon(0 0,100% 0,50% 100%);background:var(--brass)}

  /* Pedal: a small foot switch so the page shows the object, not a frame. */
  .el[data-kind="pedal"]{border-color:transparent;background:transparent;
    box-shadow:none}
  .el[data-kind="pedal"]>.pedalart{position:absolute;inset:0;
    background:linear-gradient(#2a2724,#151413);border-radius:6px;
    border:1px solid #3a3733}
  .el[data-kind="pedal"]>.pedalart>b{position:absolute;left:8%;right:8%;
    top:18%;bottom:30%;border-radius:5px;
    background:linear-gradient(160deg,#e0c078,#8a6a34);
    box-shadow:0 2px 6px rgba(0,0,0,.6)}

  /* --- drawn contents: the page shows the control, not an empty frame --- */
  .el>.rowbar{position:absolute;inset:0;display:flex;align-items:center;gap:6px;
    padding:0 8px;pointer-events:none}
  .el>.rowbar>i{width:22px;height:22px;display:flex;align-items:center;
    justify-content:center;background:#2c2a26;border:1px solid #4a453c;
    border-radius:4px;color:var(--text);font-style:normal;font-size:13px}
  .el>.rowbar>b{flex:1;height:22px;background:#0f0e0d;border:1px solid #4a453c;
    border-radius:4px;color:var(--text);font-weight:400;font-size:12px;
    padding:3px 8px;overflow:hidden;white-space:nowrap}
  .el>.rowbar>u{width:52px;height:22px;display:flex;align-items:center;
    justify-content:center;background:#2c2a26;border:1px solid #4a453c;
    border-radius:4px;color:var(--text);text-decoration:none;font-size:10px}
  /* A slider line: caption on the left, track on the right, as the plugin
     draws FREEZE LEVEL / LENGTH / HARMONIC BALANCE. */
  .el>.rowbar>.sl{flex:1;position:relative;height:4px;margin-right:4px;
    background:#2b2925;border-radius:2px;border:1px solid #4a453c}
  .el>.rowbar>.sl>em{position:absolute;left:45%;top:50%;width:11px;height:11px;
    transform:translate(-50%,-50%);border-radius:50%;background:#cfc4ae;
    box-shadow:0 1px 3px rgba(0,0,0,.7)}
  .el>.rowbar>b{font-weight:600}

  .el[data-kind="scale"]{background:#141312;overflow:hidden}
  .el>.ruler{position:absolute;inset:8px 10px 26px;pointer-events:none}
  .el>.ruler>span{position:absolute;top:18px;bottom:0;width:1px;
    background:rgba(185,160,106,.35);color:var(--dim);font-size:10px;
    text-align:center}
  /* The tick number sits above its line, centred on it. */
  .el>.ruler>span::before{content:attr(data-n);position:absolute;top:-16px;
    left:50%;transform:translateX(-50%);white-space:nowrap}
  .el>.ruler>em{position:absolute;top:0;bottom:0;width:3px;
    background:var(--brass);box-shadow:0 0 8px rgba(185,160,106,.7)}

  .el[data-kind="toggle"]{background:transparent;border-color:transparent;
    box-shadow:none}
  .el>.switch{position:absolute;inset:0;display:flex;pointer-events:none}
  .el>.switch>s{flex:1;display:flex;align-items:center;justify-content:center;
    background:#1b1a18;border:1px solid #4a453c;color:var(--dim);
    font-size:12px;letter-spacing:.1em;border-radius:4px;text-decoration:none}
  .el>.switch>s.on{background:#3a3326;color:var(--brass);border-color:var(--brass)}

  .el[data-kind="buttons"]{background:transparent;border-color:transparent;
    box-shadow:none}
  .el>.pills{position:absolute;inset:0;display:flex;gap:6px;pointer-events:none}
  .el>.pills>s{flex:1;display:flex;align-items:center;justify-content:center;
    background:#2c2a26;border:1px solid #4a453c;border-radius:4px;
    color:var(--text);font-size:11px;text-decoration:none}

  /* Plates live UNDER the window, in a row of their own: in the application they
     are centred, but a designer needs to resize them and move their contents —
     that needs a frame of their own on the page, not an overlay on the plugin. */
  #left{display:flex;flex-direction:column;gap:16px;flex:none}
  #cards{flex:none}
  #cards h4{margin:0 0 8px;font-size:13px;font-weight:600;color:var(--dim)}
  #cardrow{display:flex;gap:16px;flex-wrap:wrap;align-items:flex-start}
  #cardrow>.el{position:relative;left:auto;top:auto;width:auto;height:auto;
    min-width:240px;min-height:140px;background:var(--panelHi);border-radius:10px}
  #cardrow .cardbody{position:absolute;inset:14px 18px;pointer-events:none}
  #cardrow .cardtitle{font-size:13px;font-weight:600;color:var(--text)}

  #side{width:400px;flex:none;font-size:13px;line-height:1.45}
  #side h3{margin:0 0 8px;font-size:15px;font-weight:600}
  #side p{margin:0 0 8px;color:var(--dim)}
  #side .row{display:flex;gap:6px;margin-bottom:6px}
  #side button{flex:1;padding:7px;background:var(--panelHi);color:var(--text);
    border:1px solid var(--stroke);border-radius:4px;cursor:pointer;font:inherit}
  #side button:hover{background:var(--stroke)}
  #side select,#side input[type=number]{background:var(--glass);
    color:var(--text);border:1px solid var(--stroke);border-radius:4px;
    padding:5px;font:inherit}
  #inspect{border:1px solid var(--stroke);border-radius:6px;padding:8px;
    background:rgba(0,0,0,.25);margin-bottom:8px;font-size:12px}
  #inspect label{display:flex;align-items:center;gap:6px;margin-bottom:5px}
  #inspect input[type=text]{flex:1;min-width:0;background:var(--glass);
    color:var(--text);border:1px solid var(--stroke);border-radius:3px;padding:4px}
  #inspect .grid2{display:grid;grid-template-columns:1fr 1fr;gap:4px}
  #inspect .grid2 input{width:100%}
  #inspect .hint{color:var(--dim);font-size:11px}
  textarea{width:100%;height:210px;background:var(--glass);color:var(--text);
    border:1px solid var(--stroke);border-radius:4px;font-family:"DejaVu Sans Mono",monospace;
    font-size:11px;padding:6px;resize:vertical}
  #note{min-height:16px;color:var(--dim);font-size:12px;margin-top:4px}
  .palette{display:grid;grid-template-columns:1fr 1fr;gap:4px;margin-bottom:8px}
  .palette button{font-size:12px}
)CSS"
         << "</style>\n</head>\n<body>\n<div id=\"page\">\n"
         << "  <div id=\"left\">\n"
         << "  <div id=\"stage\"><div id=\"plugin\"><div id=\"grid\"></div>\n"
         << body
         << "  </div><div id=\"winsize\" title=\"Resize the editor window\"></div></div>\n"
         << "  <div id=\"cards\"><h4>Cards</h4><div id=\"cardrow\">\n"
         << cardBody
         << "  </div></div>\n"
         << "  </div>\n"
         << R"SIDE(
  <div id="side">
    <h3>Layout — drag, resize, retype</h3>
    <p>Blocks, panels and tabs are non-functional on purpose: they only mark
       space. Click an element to select it; its size and text show up below.</p>

    <div id="inspect">
      <div class="hint" id="selname">nothing selected</div>
      <label>Text <input type="text" id="eltext" placeholder="element text"></label>
      <div class="grid2">
        <label>x <input type="number" id="elx" step="8"></label>
        <label>y <input type="number" id="ely" step="8"></label>
        <label>w <input type="number" id="elw" step="8"></label>
        <label>h <input type="number" id="elh" step="8"></label>
      </div>
    </div>

    <p>Add a non-functional element:</p>
    <div class="palette">
      <button data-add="block">+ block</button>
      <button data-add="panel">+ panel</button>
      <button data-add="tab">+ tabs</button>
      <button data-add="label">+ text</button>
    </div>

    <div class="row">
      <button id="undo">Undo</button>
      <button id="redo">Redo</button>
      <button id="gridtoggle">Grid</button>
    </div>
    <div class="row">
      <button id="copy">Copy JSON</button>
      <button id="apply">Apply JSON</button>
    </div>
    <textarea id="out" spellcheck="false"></textarea>
    <div id="note"></div>
  </div>
</div>
<script>
)SIDE"
         << "const GRID = " << Grid::cell << ";\n"
         << "const START_W = " << W << ", START_H = " << H << ";\n"
         << R"JS(
const plugin = document.getElementById('plugin');
const stage  = document.getElementById('stage');
const noteEl = document.getElementById('note');
let win = { w: START_W, h: START_H };
let selected = null;

const snap = v => Math.round(v / GRID) * GRID;
function note(t){ noteEl.textContent = t || '';
  if (t) setTimeout(() => { if (noteEl.textContent === t) noteEl.textContent = ''; }, 2200); }

// ---- element registry -----------------------------------------------------
function els(){ return [...plugin.querySelectorAll('.el')]; }
function byName(n){ return plugin.querySelector('[data-name="' + n + '"]'); }

function applyGeometry(el, r){
  el.style.left = r.x + 'px'; el.style.top = r.y + 'px';
  el.style.width = r.w + 'px'; el.style.height = r.h + 'px';
}

function readGeometry(el){
  return { x: el.offsetLeft, y: el.offsetTop, w: el.offsetWidth, h: el.offsetHeight };
}

function minSize(el){
  const k = el.dataset.kind;
  if (k === 'knob') return 48;
  if (k === 'label') return 16;
  return 16;
}

function setText(el, txt){
  el.dataset.label = txt;
  if (el.dataset.kind === 'label') { const s = el.querySelector('.txt'); if (s) s.textContent = txt; }
  else if (el.dataset.kind === 'knob') { const s = el.querySelector('.cap'); if (s) s.textContent = txt; }
  else { const s = el.querySelector('.tag'); if (s) s.textContent = txt; }
  if (el.dataset.kind === 'tab') renderTabs(el, txt);
  if (el === selected) syncInspector();
}

// The generator sends the real point size (a title is not a caption).
// Without this every label rendered at the caption size and the page did
// not match the compiled editor.
function applyFontSize(el){
  const fs = el.dataset.fontsize ? parseInt(el.dataset.fontsize, 10) : 0;
  if (!fs) return;
  const t = el.querySelector('.txt') || el.querySelector('.cap') || el.querySelector('.tag');
  if (t) t.style.fontSize = fs + 'px';
  const spans = el.querySelectorAll('.tabs > span');
  for (const s2 of spans) s2.style.fontSize = Math.round(fs * 0.7) + 'px';
}

function renderTabs(el, txt){
  const box = el.querySelector('.tabs');
  if (!box) return;
  const names = txt.split(',').map(s => s.trim()).filter(Boolean);
  box.innerHTML = '';
  names.forEach((n, i) => {
    const s = document.createElement('span');
    s.textContent = n;
    if (i === 0) s.classList.add('on');
    box.appendChild(s);
  });
}

// ---- selection ------------------------------------------------------------
function select(el){
  els().forEach(e => e.classList.remove('sel'));
  selected = el || null;
  if (el) el.classList.add('sel');
  syncInspector();
}

function syncInspector(){
  const name = document.getElementById('selname');
  const t = document.getElementById('eltext');
  const x = document.getElementById('elx'), y = document.getElementById('ely');
  const w = document.getElementById('elw'), h = document.getElementById('elh');
  if (!selected){
    name.textContent = 'nothing selected';
    t.value = ''; x.value = y.value = w.value = h.value = '';
    return;
  }
  const r = readGeometry(selected);
  name.textContent = selected.dataset.kind + ' · ' + selected.dataset.name;
  t.value = selected.dataset.label || '';
  x.value = r.x; y.value = r.y; w.value = r.w; h.value = r.h;
  updateSizeTag(selected);
}

// Size readout drawn under a selected element: pixels plus the cell count the
// layout file stores.
function updateSizeTag(el){
  if (!el) return;
  const r = readGeometry(el);
  el.dataset.size = r.w + '×' + r.h + '  (' + (r.w / GRID) + '×' + (r.h / GRID) + ' cells)';
}

// ---- window size ----------------------------------------------------------
function setWindowSize(w, h){
  win = { w: Math.max(320, snap(w)), h: Math.max(240, snap(h)) };
  plugin.style.width = win.w + 'px';
  plugin.style.height = win.h + 'px';
  stage.style.width = win.w + 'px';
  stage.style.height = win.h + 'px';
  update();
}

(function bindWindow(){
  const grip = document.getElementById('winsize');
  let start = null;
  grip.addEventListener('mousedown', e => {
    start = { x: e.clientX, y: e.clientY, w: win.w, h: win.h };
    e.preventDefault(); e.stopPropagation();
  });
  window.addEventListener('mousemove', e => {
    if (!start) return;
    setWindowSize(start.w + (e.clientX - start.x), start.h + (e.clientY - start.y));
  });
  window.addEventListener('mouseup', () => {
    if (!start) return;
    start = null;
    if (typeof pushHistory === 'function') pushHistory();
  });
})();

// ---- drag / resize elements ----------------------------------------------
function bindElement(el){
  let drag = null;

  el.addEventListener('mousedown', e => {
    if (e.target.classList.contains('handle'))
      drag = { mode: 'size', ...readGeometry(el), sx: e.clientX, sy: e.clientY };
    else
      drag = { mode: 'move', ...readGeometry(el), sx: e.clientX, sy: e.clientY };

    select(el);
    e.preventDefault(); e.stopPropagation();
    plugin.style.cursor = drag.mode === 'size' ? 'nwse-resize' : 'grabbing';
  });

  window.addEventListener('mousemove', e => {
    if (!drag) return;
    const dx = e.clientX - drag.sx, dy = e.clientY - drag.sy;
    if (drag.mode === 'move'){
      applyGeometry(el, { x: snap(drag.x + dx), y: snap(drag.y + dy), w: drag.w, h: drag.h });
    } else if (!el.dataset.fixed){
      applyGeometry(el, { x: drag.x, y: drag.y,
        w: Math.max(minSize(el), snap(drag.w + dx)),
        h: Math.max(minSize(el), snap(drag.h + dy)) });
    }
    updateSizeTag(el);
    update();
  });

  window.addEventListener('mouseup', () => {
    if (!drag) return;
    drag = null;
    plugin.style.cursor = '';
    syncInspector();
    update();
    if (typeof pushHistory === 'function') pushHistory();
  });
}

// ---- inspector fields -----------------------------------------------------
(function bindInspector(){
  const t = document.getElementById('eltext');
  t.addEventListener('input', () => { if (selected) { setText(selected, t.value); update(); } });
  t.addEventListener('change', () => { if (typeof pushHistory === 'function') pushHistory(); });

  const nums = { elx: 'x', ely: 'y', elw: 'w', elh: 'h' };
  for (const [id, key] of Object.entries(nums)){
    const inp = document.getElementById(id);
    inp.addEventListener('change', () => {
      if (!selected) return;
      const v = parseInt(inp.value, 10);
      if (Number.isNaN(v)) { syncInspector(); return; }
      const r = readGeometry(selected);
      if (key === 'x') r.x = snap(v);
      if (key === 'y') r.y = snap(v);
      if (key === 'w') r.w = Math.max(minSize(selected), snap(v));
      if (key === 'h') r.h = Math.max(minSize(selected), snap(v));
      applyGeometry(selected, r);
      syncInspector(); update();
      if (typeof pushHistory === 'function') pushHistory();
    });
  }
})();

// ---- adding non-functional elements --------------------------------------
let counter = 0;
function addElement(kind){
  const names = els().map(e => e.dataset.name);
  let name;
  do { name = kind + '.' + (++counter); } while (names.includes(name));

  const el = document.createElement('div');
  el.className = 'el';
  el.dataset.kind = kind;
  el.dataset.name = name;
  el.dataset.label = kind === 'tab' ? 'Tab 1, Tab 2' : kind;
  if (kind === 'knob') el.innerHTML = '<div class="cap"></div><div class="handle"></div>';
  else if (kind === 'label') el.innerHTML = '<span class="txt"></span><div class="handle"></div>';
  else if (kind === 'tab') el.innerHTML = '<div class="tabs"></div><div class="handle"></div>';
  else el.innerHTML = '<span class="tag"></span><div class="handle"></div>';

  plugin.appendChild(el);
  applyGeometry(el, { x: snap(32 + counter * 8), y: snap(32 + counter * 8), w: 200, h: 64 });
  setText(el, el.dataset.label);
  bindElement(el);
  select(el);
  update();
  if (typeof pushHistory === 'function') pushHistory();
  note('added ' + name);
}

document.querySelectorAll('[data-add]').forEach(b =>
  b.addEventListener('click', () => addElement(b.dataset.add)));

// ---- JSON in both directions ---------------------------------------------
function toJSON(){
  const out = { plugin: { w: win.w, h: win.h, grid: GRID }, elements: {} };
  for (const el of els()){
    const r = readGeometry(el);
    const e = { kind: el.dataset.kind, x: r.x, y: r.y, w: r.w, h: r.h,
                text: el.dataset.label || '' };
    if (el.dataset.fontsize) e.fontSize = parseInt(el.dataset.fontsize, 10);
    out.elements[el.dataset.name] = e;
  }
  return out;
}

function update(){ document.getElementById('out').value = JSON.stringify(toJSON(), null, 2); }

// One path that puts a layout object on the page. fromJSON() parses text and
// calls this; undo/redo restores a snapshot through the same function, so a
// step back can never leave the page in a state Apply could not produce.
function applyState(data, quiet){
  if (!data || typeof data !== 'object') return false;

  let n = 0;

  if (data.plugin && (typeof data.plugin.w === 'number' || typeof data.plugin.h === 'number'))
    setWindowSize(data.plugin.w ?? win.w, data.plugin.h ?? win.h);

  // Elements: apply in place, create the ones the page does not have yet.
  const list = data.elements || {};
  for (const [name, d] of Object.entries(list)){
    if (!d || typeof d !== 'object') continue;
    let el = byName(name);
    if (!el){
      const kind = d.kind || 'block';
      el = document.createElement('div');
      el.className = 'el';
      el.dataset.kind = kind;
      el.dataset.name = name;
      el.innerHTML = kind === 'knob' ? '<div class="cap"></div><div class="handle"></div>'
                   : kind === 'label' ? '<span class="txt"></span><div class="handle"></div>'
                   : kind === 'tab' ? '<div class="tabs"></div><div class="handle"></div>'
                   : '<span class="tag"></span><div class="handle"></div>';
      plugin.appendChild(el);
      bindElement(el);
    }
    if (typeof d.kind === 'string' && d.kind !== el.dataset.kind && !el.dataset.kind){
      el.dataset.kind = d.kind;
    }
    const r = readGeometry(el);
    applyGeometry(el, {
      x: typeof d.x === 'number' ? snap(d.x) : r.x,
      y: typeof d.y === 'number' ? snap(d.y) : r.y,
      w: typeof d.w === 'number' ? Math.max(minSize(el), snap(d.w)) : r.w,
      h: typeof d.h === 'number' ? Math.max(minSize(el), snap(d.h)) : r.h
    });
    if (typeof d.text === 'string') setText(el, d.text);
    if (typeof d.fontSize === 'number') el.dataset.fontsize = String(d.fontSize);
    applyFontSize(el);
    if (d.hidden === true) el.classList.add('hidden'); else el.classList.remove('hidden');
    n++;
  }

  select(selected && byName(selected.dataset.name) ? selected : null);
  update();
  if (!quiet) note('applied ' + n + ' elements, window ' + win.w + '×' + win.h);
  return true;
}

function fromJSON(text){
  let data;
  try { data = JSON.parse(text); }
  catch (e) { note('not JSON: ' + e.message); return false; }
  if (!data || typeof data !== 'object') { note('JSON is not an object'); return false; }

  const ok = applyState(data, false);
  if (ok) pushHistory();
  return ok;
}

// ---- undo / redo ----------------------------------------------------------
// Every settled change (drag end, resize end, text edit, applied JSON, window
// resize) pushes a snapshot. Ctrl+Z steps back, Ctrl+Shift+Z forward.
const history = { stack: [], index: -1, limit: 60 };

function snapshot(){
  return JSON.stringify({ win: win, json: toJSON() });
}

function restore(snap){
  const st = JSON.parse(snap);
  if (!st) return;
  if (st.win) setWindowSize(st.win.w, st.win.h);
  if (st.json) applyState(st.json, true);
}

function pushHistory(){
  // Drop the redo tail: a new edit after undo replaces it.
  history.stack.length = history.index + 1;
  const s2 = snapshot();
  if (history.stack[history.index] === s2) return;
  history.stack.push(s2);
  if (history.stack.length > history.limit) history.stack.shift();
  history.index = history.stack.length - 1;
}

function undo(){
  if (history.index <= 0){ note('nothing to undo'); return; }
  history.index--;
  restore(history.stack[history.index]);
  note('undo');
}

function redo(){
  if (history.index >= history.stack.length - 1){ note('nothing to redo'); return; }
  history.index++;
  restore(history.stack[history.index]);
  note('redo');
}

document.getElementById('undo').onclick = undo;
document.getElementById('redo').onclick = redo;

document.getElementById('gridtoggle').onclick = () => {
  document.body.classList.toggle('nogrid');
  note(document.body.classList.contains('nogrid') ? 'grid off' : 'grid on');
};

window.addEventListener('keydown', e => {
  const mod = e.ctrlKey || e.metaKey;
  if (!mod) return;
  if (e.key === 'z' || e.key === 'Z'){
    e.preventDefault();
    if (e.shiftKey) redo(); else undo();
  } else if (e.key === 'y' || e.key === 'Y'){
    e.preventDefault(); redo();
  }
});

document.getElementById('copy').onclick = async () => {
  const t = document.getElementById('out');
  t.select();
  try { await navigator.clipboard.writeText(t.value); }
  catch (e) { document.execCommand('copy'); }
  note('copied');
};

document.getElementById('apply').onclick = () =>
  fromJSON(document.getElementById('out').value);

// Click on empty space clears the selection.
plugin.addEventListener('mousedown', e => { if (e.target === plugin) select(null); });

// Initial state: everything from the generator.
// Geometry comes from the element's own attributes: the generator writes it
// there, so the page is correct even before any script logic runs.
function applyInitialGeometry(){
  for (const el of els()){
    const x = parseInt(el.dataset.x, 10), y = parseInt(el.dataset.y, 10);
    const w = parseInt(el.dataset.w, 10), h = parseInt(el.dataset.h, 10);
    if (!Number.isNaN(x) && !Number.isNaN(y))
      applyGeometry(el, {
        x: Number.isNaN(x) ? 0 : x, y: Number.isNaN(y) ? 0 : y,
        w: Number.isNaN(w) ? 100 : Math.max(minSize(el), w),
        h: Number.isNaN(h) ? 40  : Math.max(minSize(el), h)
      });
  }
}

applyInitialGeometry();
for (const el of els()) bindElement(el);
for (const el of els()) { setText(el, el.dataset.label || el.dataset.name); applyFontSize(el); }
setWindowSize(START_W, START_H);
update();
// First snapshot: the state the page opened with, so the first edit is undoable.
pushHistory();
)JS"
         << "</script>\n</body>\n</html>\n";

    return html;
}

bool LayoutHtml::writeFile (const juce::String& path,
                            const std::vector<LayoutHtmlItem>& items,
                            juce::Rectangle<int> window,
                            const Theme& theme,
                            const juce::String& title)
{
    auto f = juce::File::isAbsolutePath (path)
                 ? juce::File (path)
                 : juce::File::getCurrentWorkingDirectory().getChildFile (path);
    f.getParentDirectory().createDirectory();
    return f.replaceWithText (build (items, window, theme, title));
}

// -----------------------------------------------------------------------------
//  LayoutDesigner
// -----------------------------------------------------------------------------
void LayoutDesigner::add (const juce::String& name, const juce::String& kind,
                          const juce::String& caption, const juce::Component* component,
                          float fontSize)
{
    if (name.isEmpty()) return;

    // Re-adding the same name replaces it: a designer that registers the same
    // element twice (once in a helper, once inline) must not write duplicates.
    for (auto& e : entries)
        if (e.name == name)
        {
            Entry n;
            n.name = name; n.kind = kind; n.caption = caption; n.text = e.text;
            n.component = component; n.fontSize = fontSize;
            e = n;
            return;
        }

    Entry n;
    n.name = name; n.kind = kind; n.caption = caption;
    n.component = component; n.fontSize = fontSize;
    entries.push_back (n);
}

void LayoutDesigner::add (const juce::String& name, const juce::String& kind,
                          const juce::String& caption, juce::Rectangle<int> bounds,
                          float fontSize)
{
    if (name.isEmpty()) return;

    for (auto& e : entries)
        if (e.name == name)
        {
            Entry n;
            n.name = name; n.kind = kind; n.caption = caption; n.text = e.text;
            n.bounds = bounds; n.fontSize = fontSize;
            e = n;
            return;
        }

    Entry n;
    n.name = name; n.kind = kind; n.caption = caption;
    n.bounds = bounds; n.fontSize = fontSize;
    entries.push_back (n);
}

void LayoutDesigner::addCard (const juce::String& name, const juce::String& caption,
                              const juce::Component& card)
{
    if (name.isEmpty()) return;

    // The frame first: a card keeps its own place in the list, children come
    // after it so the page draws them above their parent.
    for (auto& e : entries)
        if (e.name == name) { e.card = &card; e.kind = "card"; return; }

    Entry e;
    e.name = name;
    e.kind = "card";
    e.caption = caption.isNotEmpty() ? caption : name;
    e.component = &card;
    e.card = &card;
    entries.push_back (e);
}

void LayoutDesigner::collectCardItems (const Entry& cardEntry,
                                       std::vector<LayoutHtmlItem>& out) const
{
    const auto* card = cardEntry.card != nullptr ? cardEntry.card : cardEntry.component;
    if (card == nullptr) return;

    const auto origin = card->getBounds();
    if (origin.getWidth() <= 0 || origin.getHeight() <= 0) return;

    // Children live at card-local coordinates; the page places everything in
    // editor space, so each rectangle is shifted by the card's own position.
    // Only what the card actually shows is exported: a hidden control has no
    // place a designer could move.
    for (auto* c : card->getChildren())
    {
        if (c == nullptr || ! c->isVisible()) continue;

        const auto r = c->getBounds();
        if (r.getWidth() <= 0 || r.getHeight() <= 0) continue;

        LayoutHtmlItem it;
        it.name = "card." + cardEntry.name + "."
                  + (c->getName().isNotEmpty() ? c->getName() : juce::String (entries.size()));
        it.kind = "block";
        it.caption = c->getName().isNotEmpty() ? c->getName() : juce::String ("child");
        it.text = it.caption;
        it.fallback = r.translated (origin.getX(), origin.getY());
        out.push_back (it);
    }
}

void LayoutDesigner::setText (const juce::String& name, const juce::String& text)
{
    for (auto& e : entries)
        if (e.name == name) { e.text = text; return; }
}

std::vector<LayoutHtmlItem> LayoutDesigner::items() const
{
    std::vector<LayoutHtmlItem> out;
    out.reserve (entries.size());

    for (const auto& e : entries)
    {
        // A component that has not been laid out yet would export a 0x0 rect
        // and the page would then clamp it to one grid cell: a knob sitting in
        // the corner. Skipping it keeps the page honest.
        const auto r = e.component != nullptr ? e.component->getBounds() : e.bounds;
        if (r.getWidth() <= 0 || r.getHeight() <= 0) continue;

        LayoutHtmlItem it;
        it.name = e.name;
        it.kind = e.kind;
        it.caption = e.caption.isNotEmpty() ? e.caption : e.name;
        it.text = e.text.isNotEmpty() ? e.text : it.caption;
        it.fontSize = e.fontSize;
        it.fallback = r;
        out.push_back (it);

        // A card carries its own controls: they are read here, at export
        // time, so the page always shows what the card draws now.
        if (e.card != nullptr) collectCardItems (e, out);
    }
    return out;
}

juce::File LayoutDesigner::exportPage (const juce::String& pagePath, LayoutStore& layoutStore,
                                       int windowWidth, int windowHeight,
                                       const Theme& theme, const juce::String& title) const
{
    const auto list = items();
    if (list.empty()) return {};

    const juce::Rectangle<int> window { 0, 0, juce::jmax (320, windowWidth),
                                        juce::jmax (240, windowHeight) };

    LayoutHtml::writeDesign (pagePath, list, window, theme, title, layoutStore);

    auto f = juce::File::isAbsolutePath (pagePath)
                 ? juce::File (pagePath)
                 : juce::File::getCurrentWorkingDirectory().getChildFile (pagePath);
    return f.existsAsFile() ? f : juce::File();
}

bool LayoutHtml::writeDesign (const juce::String& pagePath,
                              const std::vector<LayoutHtmlItem>& items,
                              juce::Rectangle<int> window,
                              const Theme& theme,
                              const juce::String& title,
                              LayoutStore& layoutStore)
{
    // One call does both halves of an export, so a page can never describe a
    // layout the plugin does not have: the same `items` feed the HTML and the
    // JSON the editor reads back.
    const bool written = writeFile (pagePath, items, window, theme, title);

    layoutStore.setReferenceWidth (window.getWidth());
    layoutStore.setReferenceHeight (window.getHeight());

    for (const auto& it : items)
    {
        layoutStore.set (it.name, it.fallback, LayoutItem::Anchor::topLeft,
                         window.getWidth(), window.getHeight());

        // The caption is the text a designer may have retyped; storing it
        // under the element name is what applyLayoutFile() reads back.
        if (it.text.isNotEmpty() && it.text != it.name)
            layoutStore.setText (it.name, it.text);
    }

    layoutStore.save();
    return written;
}

juce::File LayoutHtml::findOrCreatePath (const juce::String& fileName, const juce::String& appName)
{
    // The page lives beside layout.json, in the product's user folder: a file
    // written next to a host binary is lost on the next host update and the
    // designer cannot find it twice.
    if (appName.isNotEmpty())
        return LayoutStore::userDataDir (appName).getChildFile (fileName);

    auto exeDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                      .getParentDirectory();
    if (exeDir == juce::File() || ! exeDir.isDirectory())
        exeDir = juce::File::getSpecialLocation (juce::File::currentApplicationFile)
                     .getParentDirectory();

    if (exeDir.isDirectory() && exeDir.hasWriteAccess())
        return exeDir.getChildFile (fileName);

    return juce::File::getCurrentWorkingDirectory().getChildFile (fileName);
}

// -----------------------------------------------------------------------------
//  Parse back
// -----------------------------------------------------------------------------
bool LayoutHtml::parse (const juce::String& json, LayoutHtmlResult& result)
{
    const auto v = juce::JSON::parse (json);
    if (! v.isObject()) return false;

    LayoutHtmlResult out;

    if (auto p = v.getProperty ("plugin", {}); p.isObject())
    {
        out.window.setSize (juce::jmax (320, Grid::snap (juce::roundToInt ((double) p.getProperty ("w", 1180)))),
                            juce::jmax (240, Grid::snap (juce::roundToInt ((double) p.getProperty ("h", 720)))));
    }
    else
    {
        out.window = { 0, 0, 1180, 720 };
    }

    auto readItem = [] (const juce::String& name, const juce::var& d, LayoutHtmlItem& it)
    {
        if (! d.isObject()) return false;
        it.name = name;
        it.kind = d.getProperty ("kind", "block").toString();
        it.text = d.getProperty ("text", "").toString();
        it.caption = it.text;
        it.fontSize = (float) (double) d.getProperty ("fontSize", 0.0);
        // Snap the position and the size separately: snapping the whole
        // rectangle snapped width+height after they were already a multiple
        // of the cell, which shifted 240x80 to 240x80 only by luck and moved
        // others by a cell. A missing w/h keeps a real size, never zero.
        const int x = Grid::snap (juce::roundToInt ((double) d.getProperty ("x", 0)));
        const int y = Grid::snap (juce::roundToInt ((double) d.getProperty ("y", 0)));
        const int w = juce::jmax (Grid::cell, Grid::snap (juce::roundToInt ((double) d.getProperty ("w", 100))));
        const int h = juce::jmax (Grid::cell, Grid::snap (juce::roundToInt ((double) d.getProperty ("h", 40))));
        it.fallback = { x, y, w, h };
        return true;
    };

    if (auto e = v.getProperty ("elements", {}); e.isObject())
        if (auto* o = e.getDynamicObject())
            for (const auto& p : o->getProperties())
            {
                LayoutHtmlItem it;
                if (readItem (p.name.toString(), p.value, it))
                    out.items.push_back (it);
            }

    // Compatibility with the older page: "blocks" and "knobs" sections.
    auto readLegacy = [&] (const char* key, const juce::String& prefix)
    {
        auto section = v.getProperty (key, {});
        if (! section.isObject()) return;
        auto* o = section.getDynamicObject();
        if (o == nullptr) return;
        for (const auto& p : o->getProperties())
        {
            LayoutHtmlItem it;
            const auto name = prefix + p.name.toString();
            if (readItem (name, p.value, it))
            {
                if (prefix == "knob.") it.kind = "knob";
                out.items.push_back (it);
            }
        }
    };
    readLegacy ("blocks", "");
    readLegacy ("knobs", "knob.");

    result = std::move (out);
    return true;
}

int LayoutHtml::apply (const juce::String& json, LayoutStore& store)
{
    LayoutHtmlResult r;
    if (! parse (json, r)) return -1;

    store.setReferenceWidth (r.window.getWidth());
    store.setReferenceHeight (r.window.getHeight());

    int n = 0;
    for (const auto& it : r.items)
    {
        store.set (it.name, it.fallback, LayoutItem::Anchor::topLeft,
                   r.window.getWidth(), r.window.getHeight());
        ++n;
    }
    return n;
}

juce::StringArray LayoutHtml::namesIn (const juce::String& json)
{
    juce::StringArray out;
    const auto v = juce::JSON::parse (json);
    if (! v.isObject()) return out;

    if (auto e = v.getProperty ("elements", {}); e.isObject())
        if (auto* o = e.getDynamicObject())
            for (const auto& p : o->getProperties())
                out.add (p.name.toString());

    for (const auto* key : { "blocks", "knobs" })
        if (auto section = v.getProperty (key, {}); section.isObject())
            if (auto* o = section.getDynamicObject())
                for (const auto& p : o->getProperties())
                    out.add (juce::String (key) + "." + p.name.toString());

    return out;
}

juce::String LayoutHtml::textOf (const LayoutHtmlResult& r, const juce::String& name)
{
    for (const auto& it : r.items)
        if (it.name == name) return it.text;
    return {};
}
} // namespace surge
