// 关卡地图、工厂舞台和指令控制台。
const char* STYLE = R"CSS(
:root {
    color-scheme: dark;
    --ink: #fff4dd;
    --muted: #ccc4de;
    --line: #5f5079;
    --gold: #ffc65c;
    --mint: #8df0bd;
    --panel: #2c2443;
    --shadow: #120e22;
}
* { box-sizing: border-box; }
body {
    margin: 0;
    min-height: 100vh;
    color: var(--ink);
    background: radial-gradient(ellipse at 50% 0, #473567, #21182f 70%);
    font: 15px/1.5 "Segoe UI", "Microsoft YaHei", system-ui, sans-serif;
}
button, textarea, select, input { font: inherit; }
:focus-visible { outline: 3px solid #ffda89; outline-offset: 3px; }
button, .export {
    display: inline-block;
    border: 1px solid #75648f;
    border-bottom: 4px solid #18112a;
    border-radius: 9px;
    padding: 7px 12px;
    background: #483862;
    color: var(--ink);
    font-weight: 700;
    text-decoration: none;
}
button { cursor: pointer; }
button:hover:not(:disabled), .export:hover { filter: brightness(1.18); }
button:active:not(:disabled) { translate: 0 2px; }
button:disabled { color: #b8acc9; background: #332a46; cursor: not-allowed; }
.primary, .level-card:not(.locked) button {
    background: var(--gold);
    border-color: #c98b35;
    color: #35200e;
}
.game-bar {
    display: flex;
    align-items: center;
    gap: 12px 20px;
    flex-wrap: wrap;
    padding: 12px max(16px, calc((100vw - 1280px) / 2));
    border-bottom: 2px solid #70588e;
    background: #211832;
    box-shadow: 0 5px 0 #170f25;
}
.brand { display: flex; gap: 10px; align-items: center; font-size: 21px; font-weight: 850; white-space: nowrap; }
.brandmark {
    width: 24px;
    height: 23px;
    border-radius: 5px;
    border-bottom: 6px solid #ad632e;
    background: var(--gold);
    box-shadow: inset 0 3px #ffe7ae;
    rotate: -8deg;
}
.progress { margin-left: auto; padding: 5px 10px; border: 1px solid var(--line); border-radius: 20px; color: var(--muted); }
.progress span { color: var(--gold); }
.main { max-width: 1328px; margin: auto; padding: 24px; }
h1, h2 { margin: 0; line-height: 1.15; }
h1 { font-size: clamp(30px, 5vw, 58px); font-weight: 850; }
h2 { font-size: 19px; }
.lead { color: var(--muted); max-width: 72ch; margin: 8px 0 0; }
.welcome {
    position: relative;
    isolation: isolate;
    display: flex;
    justify-content: space-between;
    align-items: center;
    min-height: 245px;
    padding: clamp(24px, 6vw, 76px);
    border: 2px solid #725490;
    border-bottom: 8px solid #241a35;
    border-radius: 28px;
    background:
        radial-gradient(circle at 83% 47%, #8c72b2 0%, transparent 35%),
        repeating-linear-gradient(120deg, #fff0 0 42px, #ebcfff09 42px 44px),
        linear-gradient(120deg, #3d2b58, #533874);
}
.welcome h1 { color: #fff1c7; text-shadow: 0 5px #30203b; }
.map-robot {
    display: grid;
    place-items: center;
    width: clamp(115px, 21vw, 238px);
    aspect-ratio: 1.4;
    border-radius: 50%;
    border-bottom: 8px solid #34244d;
    background: #1d16346b;
}
.map-robot .robot { width: clamp(90px, 15vw, 177px); }
.grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(min(100%, 174px), 1fr));
    gap: 18px;
    margin-top: 20px;
    padding: 24px;
    border: 2px solid #624a80;
    border-radius: 25px;
    background:
        repeating-linear-gradient(90deg, transparent 0 31px, #c098ef0c 31px 32px),
        repeating-linear-gradient(0deg, #38284e 0 31px, #452e5d 31px 32px);
    box-shadow: inset 0 3px #261b38;
}
.level-card {
    display: grid;
    position: relative;
    justify-items: center;
    align-content: start;
    gap: 8px;
    min-height: 166px;
    padding: 5px;
    text-align: center;
}
.level-card form { margin-top: auto; }
.level-index {
    position: relative;
    display: grid;
    place-items: center;
    width: 82px;
    height: 82px;
    border: 4px solid #9583ad;
    border-bottom-width: 8px;
    border-radius: 22px;
    color: #eee3fb;
    background: #3b3052;
    font: 800 35px/1 ui-monospace, Consolas, monospace;
    box-shadow: 0 7px #22172f, inset 0 2px #ffffff22;
}
.level-card:not(:last-child)::after {
    content: "";
    position: absolute;
    inset: 46px -10px auto calc(50% + 46px);
    border-top: 4px dashed #826c9d;
}
.level-card:not(:first-child)::before {
    content: "";
    position: absolute;
    inset: 46px calc(50% + 46px) auto -10px;
    border-top: 4px dashed #826c9d;
}
.level-card.available .level-index {
    border-color: #ffe6a5 #efab51 #b77132;
    background: #ffca69;
    color: #4b2c19;
    box-shadow: 0 7px #432841, 0 0 26px #ffbc5c55, inset 0 2px #fff4c6;
}
.level-card.cleared .level-index { border-color: #9ee8bd #62bb94 #3e8469; background: #7bd5aa; color: #193b32; }
.level-clear { color: var(--mint); font-size: 13px; }
.heading { padding: 0 0 18px; }
.heading h1 { margin-top: 5px; font-size: clamp(28px, 4vw, 43px); }
.eyebrow { display: inline-block; padding: 3px 9px; border-radius: 6px; background: #564071; color: #ffe0a0; font-weight: 700; }
.workbench { display: grid; grid-template-columns: minmax(0, 2fr) minmax(290px, 1fr); gap: 16px; align-items: start; }
.workbench > div { min-width: 0; }
.panel { border: 2px solid var(--line); border-bottom-width: 6px; border-radius: 18px; background: var(--panel); overflow: hidden; box-shadow: 0 6px var(--shadow); }
.panelbar, .editorbar {
    display: flex;
    justify-content: space-between;
    align-items: center;
    gap: 8px;
    padding: 10px 14px;
    font-weight: 750;
}
.panelbar { background: #403151; }
.panelbar small, .editorbar { color: var(--muted); font-size: 13px; }
.panelbar .active-label { color: var(--mint); }
.editorbar { border-top: 1px solid var(--line); }
.board {
    display: grid;
    grid-template-columns: minmax(74px, 126px) minmax(0, 1fr) minmax(74px, 126px);
    gap: 12px;
    min-height: 345px;
    padding: 18px;
    border-block: 8px solid transparent;
    background:
        radial-gradient(ellipse at 50% 45%, #8665ac60, transparent 60%) padding-box,
        repeating-linear-gradient(0deg, transparent 0 30px, #9174b536 30px 32px) padding-box,
        repeating-linear-gradient(90deg, #2d233e 0 30px, #4c3a62 30px 32px) padding-box,
        repeating-linear-gradient(130deg, #ffc65c 0 10px, #332543 10px 20px) border-box;
}
.belt-label, .hand-label { color: #fff0cc; font-size: 13px; font-weight: 750; text-align: center; }
.belt-label span { display: block; color: #e2d6ee; font-size: 12px; font-weight: 500; margin-bottom: 6px; }
.belt {
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 5px;
    min-height: 235px;
    padding: 8px 4px;
    border: 3px solid #8c79a5;
    border-bottom-width: 7px;
    border-radius: 13px;
    background: repeating-linear-gradient(#201a31 0 8px, #ffffff18 8px 10px, #201a31 10px 16px);
    box-shadow: 0 6px #21162d, inset 0 0 15px #0e0a1d;
}
.cube {
    display: grid;
    place-items: center;
    min-width: 42px;
    min-height: 37px;
    max-width: 100%;
    padding: 4px;
    border: 2px solid #eaa351;
    border-bottom: 6px solid #ad632e;
    border-radius: 8px;
    color: #542d12;
    background: #ffc578;
    box-shadow: inset 0 2px #ffeac7, 0 3px #140d2380;
    font: 750 17px ui-monospace, Consolas, monospace;
    overflow-wrap: anywhere;
    text-align: center;
}
.cube.small { font-size: 11px; }
.cube.output { color: #193b32; border-color: #80e2b4; border-bottom-color: #439273; background: #9deec7; }
.cube.empty { border: 2px dashed #ac91c2; background: #48365d; color: #ded0e7; box-shadow: none; }
.robot-zone { position: relative; display: flex; flex-direction: column; align-items: center; min-width: 0; }
.hand { min-width: 43px; max-width: 100%; margin: 4px 0; }
.robot { z-index: 1; display: block; width: 165px; max-width: 100%; height: auto; filter: drop-shadow(0 6px 4px #12091c90); }
.robot-shadow {
    width: 74%;
    max-width: 193px;
    height: 26px;
    margin-top: -14px;
    border: 2px solid #a783c4;
    border-radius: 50%;
    background: #5e467b;
    box-shadow: 0 5px #251833;
}
.floor { display: flex; flex-wrap: wrap; justify-content: center; gap: 6px; max-height: 150px; overflow: auto; margin-top: 11px; }
.slot { padding: 3px; text-align: center; min-width: 42px; max-width: 82px; }
.slot small, .more, .empty-hint { color: #e1d3ed; font-size: 12px; text-align: center; }
.target, .toolbar, .editor-actions, .upload { padding: 9px 12px; border-top: 1px solid var(--line); }
.target { display: flex; align-items: center; flex-wrap: wrap; gap: 8px 12px; }
.target-label { color: #ffe0a0; font-weight: 750; }
.chips { display: flex; flex-wrap: wrap; gap: 6px; max-height: 110px; overflow: auto; }
.chip { padding: 2px 7px; border: 1px dashed #a788bf; border-radius: 5px; background: #211a34; font-family: monospace; overflow-wrap: anywhere; }
.chip.good { color: #143d2a; background: var(--mint); border-color: var(--mint); }
.chip.bad { color: #4d1919; background: #ffb6a6; border-color: #ffb6a6; }
.toolbar, .editor-actions { display: flex; align-items: center; flex-wrap: wrap; gap: 7px; }
.toolbar { background: #3d2f54; }
.toolbar .primary { min-width: 110px; }
.stats { display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 6px; margin-top: 11px; }
.stat { padding: 6px 11px; border: 1px solid var(--line); border-radius: 8px; background: #251d38; }
.stat small, .stat strong span { color: var(--muted); font-size: 12px; }
.stat strong { display: block; color: #ffda91; font: 750 20px/1.3 ui-monospace, Consolas, monospace; }
.stat strong span { margin-left: 4px; }
.editor, .code {
    display: block;
    width: 100%;
    height: 228px;
    padding: 12px 0;
    border: 0;
    background: #171426;
    color: #fff0d9;
    font: 14px/1.7 ui-monospace, Consolas, monospace;
}
.editor { padding: 12px 15px; resize: vertical; outline-offset: -3px; }
.editor::placeholder { color: #bdb1d0; }
.code { overflow: auto; }
.code-line { display: flex; padding: 2px 12px; gap: 12px; white-space: pre-wrap; overflow-wrap: anywhere; }
.line-no { width: 32px; flex: none; text-align: right; color: #d2bedf; }
.code-text { min-width: 0; }
.code-line.current, .code-line.error { border-left: 4px solid var(--gold); padding-left: 8px; background: #59422e; }
.code-line.error { border-color: #ffab94; background: #633645; }
.editor-hint, .help { color: var(--muted); font-size: 13px; }
.help, .notice, .result { margin-top: 12px; border: 1px solid var(--line); border-radius: 9px; padding: 9px 12px; background: var(--panel); }
.help summary { cursor: pointer; color: var(--ink); font-weight: 700; }
.help dl { display: grid; grid-template-columns: max-content 1fr; gap: 4px 12px; }
.help dd { margin: 0; }
.notice { overflow-wrap: anywhere; }
.notice.error, .result.fail { color: #ffceb9; background: #592f43; border-color: #ce8090; }
.result { color: #e1ffd9; background: #264c42; border-color: #75be9d; }
.result strong { color: inherit; font-size: 19px; }
.result p { margin: 4px 0 8px; }
.upload { display: flex; align-items: center; flex-wrap: wrap; gap: 8px; }
.upload input { width: min(100%, 208px); color: var(--muted); font-size: 13px; }
.speed { padding: 7px 4px; border: 1px solid var(--line); border-radius: 6px; background: #342a48; color: var(--ink); }
@media (max-width: 820px) {
    .workbench { grid-template-columns: minmax(0, 1fr); }
}
@media (max-width: 540px) {
    .main { padding: 16px 10px 24px; }
    .game-bar { gap: 8px; }
    .brand { font-size: 17px; }
    .nav button { padding: 4px 6px; font-size: 13px; }
    .progress { padding: 4px 6px; font-size: 12px; }
    .welcome { min-height: 165px; padding: 17px; gap: 4px; }
    .grid { grid-template-columns: repeat(2, minmax(0, 1fr)); padding: 12px; }
    .board { grid-template-columns: 62px minmax(0, 1fr) 62px; min-height: 286px; padding: 8px; gap: 6px; }
    .belt-label, .belt-label span { font-size: 11px; }
    .robot { width: 115px; }
}
@keyframes move-belt {
    to { background-position-y: 16px; }
}
@keyframes robot-running {
    50% { transform: translateY(-4px); }
}
@media (prefers-reduced-motion: no-preference) {
    .running .belt { animation: move-belt .55s linear infinite; }
    .running .robot { animation: robot-running .75s ease-in-out infinite; }
}
@media (prefers-reduced-motion: reduce) {
    button:active:not(:disabled) { translate: none; }
}
)CSS";
