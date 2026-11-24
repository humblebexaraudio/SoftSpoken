#!/usr/bin/env python3
"""Builds docs/SoftSpoken User Guide.pdf (same layout as the Frazzler user guide).

    pip install reportlab
    python3 docs/make_user_guide.py

Screenshots come from docs/images. Edit the text below and run it again.
"""
import os
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.pagesizes import letter
from reportlab.lib.styles import ParagraphStyle, getSampleStyleSheet
from reportlab.lib.units import inch
from reportlab.platypus import (CondPageBreak, Image, KeepTogether, ListFlowable, ListItem, PageBreak, Paragraph,
                                SimpleDocTemplate, Spacer, Table, TableStyle)

HERE = os.path.dirname(os.path.abspath(__file__))
IMG = os.path.join(HERE, "images")

# Humble Bexar bear head icon, centred at the top of the cover page (Humble-Bexar-Logo-Options.md)
BEAR_ICON = os.path.join(os.path.dirname(HERE), "Resources", "logo", "humble-bexar-bear-head-icon.png")
OUT = os.path.join(HERE, "SoftSpoken User Guide.pdf")

PRODUCT = "SoftSpoken"
VERSION = "1.1.0"
COMPANY = "Humble Bexar Audio"

ORANGE = colors.HexColor("#b5572b")
BLUE = colors.HexColor("#3e4b5a")
INK = colors.HexColor("#1d2024")
GREY = colors.HexColor("#6b7078")
ROW = colors.HexColor("#f3f4f6")
RULE = colors.HexColor("#c4c7cb")

ss = getSampleStyleSheet()
body = ParagraphStyle("body", parent=ss["BodyText"], fontName="Helvetica", fontSize=10, leading=14, textColor=INK, spaceAfter=6)
small = ParagraphStyle("small", parent=body, fontSize=8.8, leading=11.5, spaceAfter=0)
smallb = ParagraphStyle("smallb", parent=small, fontName="Helvetica-Bold")
th = ParagraphStyle("th", parent=small, fontName="Helvetica-Bold", textColor=colors.white)
h1 = ParagraphStyle("h1", parent=body, fontName="Helvetica-Bold", fontSize=17, leading=21, textColor=INK, spaceBefore=4, spaceAfter=8)
h2 = ParagraphStyle("h2", parent=body, fontName="Helvetica-Bold", fontSize=12, leading=15, textColor=BLUE, spaceBefore=10, spaceAfter=4)
note = ParagraphStyle("note", parent=body, fontSize=9, leading=12.5, textColor=GREY)
cover_t = ParagraphStyle("ct", parent=body, fontName="Helvetica-Bold", fontSize=34, leading=40, alignment=TA_CENTER)
cover_s = ParagraphStyle("cs", parent=body, fontSize=13, leading=18, alignment=TA_CENTER, textColor=GREY)
cover_c = ParagraphStyle("cc", parent=body, fontName="Helvetica-BoldOblique", fontSize=16, leading=20, alignment=TA_CENTER, textColor=ORANGE)


def P(t, s=body):
    return Paragraph(t, s)


def bullets(items, style=body):
    return ListFlowable([ListItem(P(i, style), leftIndent=12) for i in items],
                        bulletType="bullet", start="\u2022", leftIndent=12, bulletFontSize=8)


def steps(items):
    return ListFlowable([ListItem(P(i), leftIndent=14) for i in items], bulletType="1", leftIndent=14,
                        bulletFontName="Helvetica-Bold", bulletFontSize=9.5)


def table(header, rows, widths):
    data = [[P(h, th) for h in header]]
    for r in rows:
        data.append([P(r[0], smallb)] + [P(c, small) for c in r[1:]])
    t = Table(data, colWidths=[w * inch for w in widths], repeatRows=1)
    style = [("BACKGROUND", (0, 0), (-1, 0), BLUE),
             ("VALIGN", (0, 0), (-1, -1), "TOP"),
             ("LINEBELOW", (0, 1), (-1, -1), 0.4, RULE),
             ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
             ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5)]
    for i in range(2, len(data), 2):
        style.append(("BACKGROUND", (0, i), (-1, i), ROW))
    t.setStyle(TableStyle(style))
    return t


def shot(name, width=6.5):
    path = os.path.join(IMG, name)
    img = Image(path, width=width * inch, height=width * inch * 600 / 900)
    img.hAlign = "CENTER"
    return img


def footer(canvas, doc):
    canvas.saveState()
    canvas.setStrokeColor(ORANGE)
    canvas.setLineWidth(1.2)
    canvas.line(0.75 * inch, 0.62 * inch, letter[0] - 0.75 * inch, 0.62 * inch)
    canvas.setFont("Helvetica", 8)
    canvas.setFillColor(GREY)
    canvas.drawString(0.75 * inch, 0.45 * inch, f"{PRODUCT} User Guide  \u00b7  {COMPANY}  \u00b7  Version {VERSION}")
    canvas.drawRightString(letter[0] - 0.75 * inch, 0.45 * inch, f"Page {doc.page}")
    canvas.restoreState()


def cover(canvas, doc):
    canvas.saveState()
    canvas.setFillColor(ORANGE)
    canvas.rect(0, letter[1] - 0.35 * inch, letter[0], 0.35 * inch, stroke=0, fill=1)
    canvas.rect(0, 0, letter[0], 0.35 * inch, stroke=0, fill=1)
    canvas.restoreState()


s = []

# ---------------------------------------------------------------- cover
s += [Spacer(1, 0.05 * inch), Image(BEAR_ICON, width=1.05 * inch, height=1.05 * inch), Spacer(1, 0.12 * inch),
      P(PRODUCT, cover_t), P("Vocal De-Esser / De-Plosive", cover_s), Spacer(1, 4),
      P("User Guide \u00b7 Version " + VERSION, cover_s), Spacer(1, 0.35 * inch), shot("silver.png", 6.6),
      Spacer(1, 0.35 * inch), P(COMPANY, cover_c), PageBreak()]

# ---------------------------------------------------------------- intro
s += [P("Welcome", h1),
      P("SoftSpoken removes two problems from a vocal: harsh <b>S sounds</b> (sibilance: s, sh, ch, z, t) and "
        "<b>pops</b> (plosives: the bursts of air from p and b). Press <b>LEARN</b>, play the vocal, and SoftSpoken "
        "measures your singer and sets itself up. It only acts at the moment an S or pop happens, so the rest of the "
        "performance passes through untouched."),
      P("What's in this guide", h2),
      bullets(["<b>1. Installing</b> on macOS, Windows and iPhone/iPad",
               "<b>2. Getting started</b> with Learn",
               "<b>3. Controls</b>",
               "<b>4. The faceplate</b> and its finishes",
               "<b>5. Starting settings</b>",
               "<b>6. Troubleshooting</b>",
               "<b>7. Uninstalling</b>"]),
      P("System requirements", h2),
      table(["Platform", "Formats", "Requires"],
            [["macOS", "Audio Unit, VST3, standalone app", "macOS 10.13 High Sierra or later (including Monterey, Ventura, Sonoma, Sequoia and Tahoe), Intel or Apple Silicon"],
             ["Windows", "VST3, standalone app", "64-bit Windows 10 or 11"],
             ["iPhone / iPad", "AUv3 inside the SoftSpoken app", "iOS / iPadOS 12 or later"]],
            [1.3, 2.2, 3.0]),
      PageBreak()]

# ---------------------------------------------------------------- 1 installing
s += [CondPageBreak(3.2 * inch), P("1. Installing", h1),
      P("macOS", h2),
      steps(["Quit your DAW.",
             "Double-click <b>SoftSpoken-1.1.0-macOS.pkg</b> and follow the steps. <b>Customize</b> lets you choose "
             "the Audio Unit, the VST3 and this guide.",
             "If macOS says the installer can't be opened, Control-click it and choose <b>Open</b>. Or allow it in "
             "<b>System Settings \u2192 Privacy &amp; Security</b> (macOS 13 Ventura and later) or <b>System Preferences "
             "\u2192 Security &amp; Privacy</b> (macOS 10.13 to 12), then click <b>Open Anyway</b>."]),
      Spacer(1, 4),
      table(["Item", "Installed to"],
            [["Audio Unit (Logic Pro, GarageBand, MainStage)", "/Library/Audio/Plug-Ins/Components/SoftSpoken.component"],
             ["VST3 (Ableton Live, Cubase, Reaper, Studio One, Bitwig, FL Studio)", "/Library/Audio/Plug-Ins/VST3/SoftSpoken.vst3"],
             ["User guide", "/Applications/Humble Bexar Audio/SoftSpoken User Guide.pdf"]],
            [2.9, 3.6]),
      P("Windows", h2),
      steps(["Close your DAW.",
             "Run <b>SoftSpoken-1.1.0-Windows-Setup.exe</b>. If SmartScreen warns you, click <b>More info \u2192 Run "
             "anyway</b>. The installer isn't code-signed yet.",
             "Choose what to install (VST3, standalone app, user guide) and click <b>Install</b>."]),
      Spacer(1, 4),
      table(["Item", "Installed to"],
            [["VST3 plug-in", "C:\\Program Files\\Common Files\\VST3\\SoftSpoken.vst3"],
             ["Standalone app", "C:\\Program Files\\Humble Bexar Audio\\SoftSpoken\\SoftSpoken.exe"],
             ["User guide and Quick Start", "C:\\Program Files\\Humble Bexar Audio\\SoftSpoken\\, plus Start menu "
                                            "\u2192 Humble Bexar Audio \u2192 SoftSpoken"]],
            [2.0, 4.5]),
      P("iPhone and iPad", h2),
      P("On iOS, SoftSpoken is an app with the <b>SoftSpoken Audio Unit (AUv3)</b> inside it. Apple only allows apps "
        "to be installed through the App Store, TestFlight or Xcode, so there's no installer file like on a computer."),
      steps(["Install the SoftSpoken app from TestFlight or the App Store, or from Xcode for your own devices.",
             "Open the SoftSpoken app once, so iOS registers the plug-in.",
             "In Logic Pro for iPad, GarageBand, AUM, Cubasis or any AUv3 host, add it as an effect on a vocal track: "
             "<b>Audio Units \u2192 Humble Bexar Audio \u2192 SoftSpoken</b>."]),
      P("The standalone app can also process the microphone live.", note),
      CondPageBreak(2.6 * inch), P("Finding SoftSpoken in your DAW", h2),
      table(["DAW", "Where to find it", "If it's missing"],
            [["Logic Pro / GarageBand", "Audio FX \u2192 Audio Units \u2192 Humble Bexar Audio \u2192 SoftSpoken",
              "Logic Pro \u2192 Settings (Preferences) \u2192 Plug-in Manager \u2192 select SoftSpoken \u2192 Reset &amp; Rescan Selection"],
             ["Ableton Live", "Plug-Ins \u2192 Humble Bexar Audio",
              "Settings \u2192 Plug-Ins \u2192 turn on Use VST3 Plug-In System Folders \u2192 Rescan"],
             ["Cubase / Nuendo", "Inserts \u2192 Dynamics \u2192 SoftSpoken", "Studio \u2192 VST Plug-in Manager \u2192 rescan"],
             ["FL Studio", "Mixer slot \u2192 Humble Bexar Audio", "Options \u2192 Manage plugins \u2192 Find more plugins"],
             ["Reaper", "FX browser \u2192 VST3 \u2192 SoftSpoken", "Preferences \u2192 Plug-ins \u2192 VST \u2192 Re-scan"],
             ["Studio One", "Effects \u2192 Humble Bexar Audio", "Options \u2192 Locations \u2192 VST Plug-ins \u2192 Reset Blacklist, restart"],
             ["iPad / iPhone hosts", "Audio Units \u2192 Humble Bexar Audio", "Open the SoftSpoken app once, then restart the host"]],
            [1.35, 2.35, 2.8]),
      ]

# ---------------------------------------------------------------- 2 getting started
s += [CondPageBreak(3.2 * inch), P("2. Getting started with Learn", h1),
      steps(["<b>Insert SoftSpoken first</b> on the vocal track, before any compressor or EQ boost. A compressor would "
             "make pops pump and S sounds louder.",
             "<b>Press LEARN.</b> Its LED blinks green. Play the vocal: a verse and a chorus is ideal. The screen counts "
             "the S sounds and pops it hears.",
             "<b>Press STOP.</b> SoftSpoken sets the sibilance Freq, Threshold and Range, and the plosive Threshold and "
             "Cutoff. The screen shows what it found, e.g. <i>S peak 7.15 kHz | 8 pops, cutoff 123 Hz</i>. If you "
             "forget, it stops by itself after 60 seconds of singing.",
             "<b>Check with LISTEN.</b> Press LISTEN in the Sibilance section: you should hear only S sounds. Press "
             "LISTEN in the Plosives section: you should hear only thumps. Hear vowels or words? Raise that section's "
             "Threshold a little. An S or pop gets through? Lower Threshold.",
             "<b>Turn LISTEN off</b> and set <b>Range</b> to taste: 4\u20136 dB sounds natural; 8\u201312 dB is for a very spitty take."]),
      Spacer(1, 6),
      P("Press <b>? INSTRUCTIONS</b> on the faceplate at any time for a short version of this guide.", note),
      ]

# ---------------------------------------------------------------- 3 controls
s += [CondPageBreak(3.2 * inch), P("3. Controls", h1),
      table(["Control", "Range", "What it does"],
            [["LEARN / STOP", "button", "Starts and stops the analysis. The green LED blinks while listening. Learn sets "
              "Freq, Threshold and Range for sibilance, and Threshold and Cutoff for plosives."],
             ["Screen", "last 8 s", "Grey is the vocal, coral from the top is S reduction, and blue from the bottom is "
              "pops being removed. The green line shows Learn's progress and results."],
             ["Sibilance ON", "on/off", "Turns the de-esser on (red LED) or off, with a click-free fade."],
             ["WIDE", "on/off", "Off (Band): cuts only around Freq, the most transparent setting. On (amber LED): turns "
              "down everything above Freq, which is stronger and a little darker."],
             ["Sibilance LISTEN", "on/off", "Plays only what the de-esser is removing (amber LED)."],
             ["Sibilance THRESHOLD", "\u221260 to 0 dB", "Level of the S band where de-essing starts. Lower catches more."],
             ["RANGE", "0 to 24 dB", "The most an S is turned down."],
             ["FREQ", "2 to 12 kHz", "Centre of the S band. About 4\u20135 kHz for \u201csh\u201d, 6\u20139 kHz for \u201cs\u201d."],
             ["REDUCTION meter", "0 to 18 dB", "How much S sounds are being turned down right now."],
             ["Plosives ON", "on/off", "Turns the de-plosive on (blue LED) or off."],
             ["Plosives LISTEN", "on/off", "Plays only what the de-plosive is removing."],
             ["Plosives THRESHOLD", "\u221260 to 0 dB", "Low-end level where de-popping starts. Lower is more sensitive."],
             ["CUTOFF", "60 to 400 Hz", "How high the low-cut filter sweeps on a pop. Raise it if pops still thump."],
             ["POP FILTER meter", "0 to 100 %", "How far the filter has swept up right now."],
             ["OUTPUT", "\u221224 to +24 dB", "Output level trim."],
             ["FINISH", "8 small circles", "Faceplate finish (bottom left). See section 4."],
             ["? INSTRUCTIONS", "button", "Opens the built-in instructions. Click CLOSE or outside the text to return."]],
            [1.45, 1.0, 4.05]),
      P("How it works", h2),
      bullets(["<b>De-essing:</b> SoftSpoken only cuts when the high frequencies are both above Threshold <i>and</i> "
               "dominate the sound, so bright vowels and airy tone are left alone. When nothing is being cut, the "
               "signal passes through bit for bit.",
               "<b>De-plosive:</b> on a pop, a steep low-cut filter sweeps up to Cutoff and back down over about 70 ms. "
               "Between pops it rests below the range of hearing, so the voice keeps its warmth.",
               "<b>Lookahead:</b> SoftSpoken looks 5 ms ahead so it catches each S and pop before it happens. Your DAW "
               "compensates for this automatically."]),
      P("Handling the controls", h2),
      bullets(["<b>Knobs:</b> drag up or down. Double-click to return to the default. Click the number under a knob to type a value.",
               "<b>Resizing:</b> drag the bottom-right corner. The faceplate scales from half to double size.",
               "<b>Touch (iPad / iPhone):</b> drag knobs up or down with one finger; tap buttons.",
               "<b>Automation:</b> every knob and button can be automated. Learn and Finish can't."]),
      ]

# ---------------------------------------------------------------- 4 faceplate
s += [CondPageBreak(3.2 * inch), P("4. The faceplate and its finishes", h1),
      P("The faceplate has four Phillips screws, machined aluminium knobs with black knurled skirts over a printed "
        "scale, metal push buttons with built-in LEDs, LED-ladder meters and a black glass screen. Six finishes are "
        "brushed metal; the two Polished Enamel finishes are smooth, glossy paint. "
        "\u201cHumble Bexar Audio\u201d is at the top right on every finish."),
      P("Choose a finish with the small round <b>FINISH</b> swatches at the <b>bottom left of the faceplate</b>; the "
        "selected one has a green ring and its name is shown beside them. Right-clicking "
        "the faceplate, or clicking the SoftSpoken logo, gives the same choices. The finish only changes the look. It's "
        "saved with your session, and the last finish you pick becomes the default for new instances."),
      table(["Finish", "Look", "Lettering"],
            [["Silver", "Brushed aluminium", "Black"],
             ["Gunmetal Blue", "Brushed dark blued steel", "White"],
             ["Burnt Orange", "Brushed burnt-orange metal", "White"],
             ["Vintage", "Aged champagne brass with darker worn edges and a light patina", "Dark brown"],
             ["Glacier Blue", "Brushed icy pale-blue metal", "Dark slate"],
             ["Pecan", "Brushed warm-brown metal", "Cream"],
             ["Polished Enamel Cream", "Smooth, glossy cream paint (no brushing)", "Dark brown"],
             ["Polished Enamel Black", "Smooth, glossy black paint (no brushing)", "Ivory"]],
            [1.7, 3.4, 1.4]),
      Spacer(1, 8)]

finish_shots = [("Silver", "silver.png"), ("Gunmetal Blue", "gunmetal-blue.png"), ("Burnt Orange", "burnt-orange.png"),
                ("Vintage", "vintage.png"), ("Glacier Blue", "glacier-blue.png"), ("Pecan", "pecan.png"),
                ("Polished Enamel Cream", "enamel-cream.png"), ("Polished Enamel Black", "enamel-black.png")]
cap = ParagraphStyle("cap", parent=smallb, alignment=TA_CENTER, spaceBefore=2)
for i in range(0, len(finish_shots), 2):
    row = [[shot(f, 3.15), P(n, cap)] for n, f in finish_shots[i:i + 2]]
    grid = Table([row], colWidths=[3.3 * inch, 3.3 * inch])
    grid.setStyle(TableStyle([("VALIGN", (0, 0), (-1, -1), "TOP"), ("BOTTOMPADDING", (0, 0), (-1, -1), 8)]))
    s.append(grid)

# ---------------------------------------------------------------- 5 starting settings
s += [CondPageBreak(3.2 * inch), P("5. Starting settings", h1),
      P("Learn is the quickest way to set SoftSpoken up. If you'd rather start by hand, try these:"),
      table(["Source", "Sibilance", "Plosives"],
            [["Male pop vocal", "Freq 5.5\u20136.5 kHz, Range 6\u20138 dB, Band", "Cutoff 120\u2013150 Hz"],
             ["Female pop vocal", "Freq 7\u20138.5 kHz, Range 6\u20138 dB, Band", "Cutoff 100\u2013130 Hz"],
             ["Spoken word / podcast", "Freq 5\u20136 kHz, Range 8\u201310 dB, Wide", "Cutoff 150\u2013200 Hz"],
             ["Very bright, spitty take", "Wide, Range 10\u201312 dB", "as needed"],
             ["Rap with close-mic pops", "Band, Range 6 dB", "Cutoff 180\u2013250 Hz"]],
            [1.8, 2.9, 1.8]),
      P("Tips", h2),
      bullets(["<b>Learn on the busiest part.</b> The more S sounds and pops it hears, the better its settings.",
               "<b>Learn again</b> when you change singer, microphone or mic distance.",
               "<b>Comp first, then Learn.</b> If you comp takes, run Learn on the finished comp.",
               "<b>Don't over-de-ess.</b> If the singer starts to sound lispy, lower Range or raise Threshold.",
               "<b>Tracking live:</b> you'll hear the 5 ms lookahead as a slight delay."]),
      ]

# ---------------------------------------------------------------- 6 troubleshooting
s += [CondPageBreak(3.2 * inch), P("6. Troubleshooting", h1),
      table(["Problem", "Fix"],
            [["The plug-in doesn't appear", "Rescan plug-ins (section 1). On macOS, run <font face='Courier'>auval -v aufx Sfsp Hmbx</font> "
              "in Terminal; it should end with \u201cAU VALIDATION SUCCEEDED\u201d. On iOS, open the SoftSpoken app once."],
             ["macOS won't open the installer", "Control-click it and choose Open, or allow it in Privacy &amp; Security (section 1)."],
             ["Windows SmartScreen blocks the installer", "Click More info \u2192 Run anyway."],
             ["Learn says it heard almost nothing", "Make sure the track is playing while Learn is lit, and that the vocal isn't muted or bypassed."],
             ["\u201cNo clear S sounds\u201d after Learn", "The take may simply not be sibilant. Keep the defaults, or set Freq and Threshold by ear with LISTEN on."],
             ["\u201cNo pops found\u201d", "Good news. The plosive Threshold is still set safely above the voice's normal low end."],
             ["Vowels sound dull", "Raise Sibilance Threshold, turn WIDE off, or lower Range."],
             ["The voice loses low end on some words", "Raise Plosives Threshold or lower Cutoff."],
             ["No sound at all", "Check that LISTEN is off: with LISTEN on, you only hear what's being removed."],
             ["Pops or S sounds slightly early or late", "Make sure your DAW's plug-in delay compensation is on."]],
            [2.2, 4.3]),
      Spacer(1, 10)]

# ---------------------------------------------------------------- 7 uninstalling
s += [CondPageBreak(3.2 * inch), P("7. Uninstalling", h1),
      P("macOS", h2),
      P("Quit your DAW, then delete these files (Finder \u2192 Go \u2192 Go to Folder):"),
      bullets(["/Library/Audio/Plug-Ins/Components/SoftSpoken.component",
               "/Library/Audio/Plug-Ins/VST3/SoftSpoken.vst3",
               "/Applications/Humble Bexar Audio/SoftSpoken User Guide.pdf",
               "Optional: ~/Library/Application Support/Humble Bexar Audio/SoftSpoken.settings (the remembered finish)"], small),
      P("Windows", h2),
      P("Open <b>Settings \u2192 Apps</b>, choose <b>SoftSpoken (Humble Bexar Audio)</b> and click <b>Uninstall</b>. "
        "This removes the VST3, the standalone app, the guide and the Start menu shortcuts."),
      P("iPhone and iPad", h2),
      P("Touch and hold the SoftSpoken app icon and choose <b>Remove App \u2192 Delete App</b>. The plug-in is removed with it."),
      Spacer(1, 8),
      P("SoftSpoken is an independent design by Humble Bexar Audio. It isn't affiliated with any other maker of "
        "de-essing or de-plosive tools.", note)]

doc = SimpleDocTemplate(OUT, pagesize=letter, leftMargin=0.75 * inch, rightMargin=0.75 * inch,
                        topMargin=0.75 * inch, bottomMargin=0.85 * inch,
                        title=f"{PRODUCT} User Guide", author=COMPANY, subject="Vocal de-esser and de-plosive")
doc.build(s, onFirstPage=cover, onLaterPages=footer)
print("Wrote", OUT)
