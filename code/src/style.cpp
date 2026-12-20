// 浏览器界面的布局、积木颜色和运行状态样式。
const char* STYLE = R"CSS(
:root {
    color-scheme: light;
    --ink: #152949;
    --muted: #52647f;
    --line: #d9e2ef;
    --blue: #254fb3;
    --nav: #142747;
    --paper: #f2f6fc;
}
* { box-sizing: border-box; }
body {
    margin: 0;
    background: var(--paper);
    color: var(--ink);
    font: 15px/1.55 "Segoe UI", "Microsoft YaHei", system-ui, sans-serif;
}
button, input, textarea, select { font: inherit; }
button, a, input, textarea, select { outline-offset: 3px; }
:focus-visible { outline: 2px solid #557df2; }
button, .export {
    border: 1px solid var(--line);
    border-radius: 8px;
    padding: 8px 13px;
    background: white;
    color: var(--ink);
    font-weight: 600;
}
button { cursor: pointer; }
button:hover:not(:disabled), .export:hover { background: #eaf1ff; }
button:disabled { cursor: not-allowed; color: #5c6d84; background: #edf1f7; }
.primary { border-color: var(--blue); background: var(--blue); color: white; }
button.primary:hover:not(:disabled) { background: #1c3c8b; }
.sidebar {
    display: flex;
    flex-wrap: wrap;
    gap: 12px 26px;
    align-items: center;
    padding: 14px max(20px, calc((100vw - 1320px) / 2));
    color: white;
    background: var(--nav);
}
.brand { display: flex; align-items: center; gap: 11px; white-space: nowrap; font-size: 20px; font-weight: 750; }
.brandmark {
    width: 25px;
    height: 25px;
    border: 3px solid #ffad64;
    border-bottom-width: 7px;
    border-radius: 5px;
}
.nav { display: flex; gap: 6px; flex: 1; overflow-x: auto; padding: 4px; }
.nav form { flex: none; }
.nav button {
    display: flex;
    align-items: center;
    gap: 7px;
    white-space: nowrap;
    border-color: transparent;
    background: #20385e;
    color: #edf4ff;
    font-size: 13px;
}
.nav button.active, .nav button:hover:not(:disabled) { background: #365c9a; }
.nav button:disabled { color: #adbbd1; background: transparent; }
.navnum, .navstatus { color: #ffc48d; font-family: monospace; }
.navsmall { display: none; }
.sidebar-foot { font-size: 13px; color: #d1def3; }
.main { max-width: 1368px; min-width: 0; margin: auto; padding: 22px 24px 38px; }
.topbar { display: flex; justify-content: space-between; gap: 10px; align-items: center; color: var(--muted); font-size: 13px; }
.pill { padding: 4px 9px; border-radius: 6px; background: #e5edfa; color: #294e93; font-size: 12px; }
h1, h2 { margin: 0; line-height: 1.2; }
h1 { font-size: clamp(30px, 5vw, 47px); }
h2 { font-size: 21px; }
.lead { color: var(--muted); max-width: 68ch; margin: 10px 0 0; }
.welcome {
    display: flex;
    justify-content: space-between;
    align-items: center;
    gap: 16px;
    margin: 18px 0 20px;
    padding: clamp(20px, 4vw, 42px);
    border-radius: 16px;
    background: linear-gradient(115deg, #162b50, #284c85);
    color: white;
}
.welcome .lead { color: #dbe8ff; }
.mini-track { display: flex; align-items: center; gap: 8px; }
.mini-track span { color: #dce8fa; font-size: 23px; }
.grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(min(100%, 245px), 1fr)); gap: 14px; }
.level-card {
    display: flex;
    flex-direction: column;
    min-height: 205px;
    padding: 18px;
    border: 1px solid var(--line);
    border-top: 4px solid var(--blue);
    border-radius: 10px;
    background: white;
}
.level-card.locked { border-top-color: #97a7bd; }
.level-top { display: flex; justify-content: space-between; align-items: center; margin-bottom: 14px; }
.level-index, .eyebrow { color: var(--muted); font-size: 13px; font-weight: 650; }
.level-card p { margin: 10px 0 16px; color: var(--muted); font-size: 14px; }
.level-card form { margin-top: auto; }
.level-card button { width: 100%; }
.heading { padding: 19px 0 20px; }
.heading h1 { margin-top: 5px; }
.workbench { display: grid; grid-template-columns: minmax(0, 1.6fr) minmax(310px, 1fr); gap: 18px; align-items: start; }
.workbench > div { min-width: 0; }
.panel { border: 1px solid var(--line); border-radius: 12px; background: white; overflow: hidden; }
.panelbar, .editorbar {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 8px;
    padding: 12px 16px;
    border-bottom: 1px solid var(--line);
    font-weight: 700;
}
.panelbar small, .editorbar { color: var(--muted); font-size: 12px; }
.editorbar { background: #f6f8fd; }
.board {
    display: grid;
    grid-template-columns: minmax(70px, 108px) minmax(0, 1fr) minmax(70px, 108px);
    gap: 10px;
    padding: 14px;
    background: #ecf3ff radial-gradient(#c3d3ee 1px, transparent 1px) 0 0 / 15px 15px;
}
.belt-label, .hand-label { color: #344e78; font-size: 13px; font-weight: 700; text-align: center; }
.belt-label span { display: block; font-size: 12px; font-weight: 400; margin: 2px 0 7px; }
.belt {
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 6px;
    min-height: 222px;
    padding: 8px 4px;
    border: 1px solid #cadaf3;
    border-radius: 8px;
    background: repeating-linear-gradient(#dfeafb 0 5px, #e9f1ff 5px 10px);
}
.cube {
    display: grid;
    place-items: center;
    min-width: 42px;
    min-height: 37px;
    max-width: 100%;
    padding: 4px;
    border: 1px solid #ac591c;
    border-bottom-width: 4px;
    border-radius: 6px;
    color: #572801;
    background: #ffc088;
    font: 700 17px ui-monospace, Consolas, monospace;
    overflow-wrap: anywhere;
    text-align: center;
}
.cube.small, .slot .cube.small { font-size: 11px; }
.cube.output { color: #14366e; border-color: #4f78c6; background: #b9d3ff; }
.cube.empty { border: 1px dashed #8197b6; background: #edf3ff; color: #52647f; }
.robot-zone { display: flex; flex-direction: column; align-items: center; min-width: 0; }
.hand { min-width: 48px; max-width: 100%; margin: 5px 0; }
.robot { display: block; width: 132px; max-width: 100%; height: auto; }
.robot-shadow { width: 63%; max-width: 93px; height: 8px; border-radius: 50%; background: #7892c32e; }
.floor { display: flex; flex-wrap: wrap; justify-content: center; gap: 6px; max-height: 150px; overflow: auto; margin-top: 10px; }
.slot { text-align: center; min-width: 42px; max-width: 82px; }
.slot small, .no-slots, .more { color: var(--muted); font-size: 12px; text-align: center; }
.no-slots { margin-top: 12px; }
.target, .toolbar, .editor-actions, .upload { padding: 11px 14px; border-top: 1px solid var(--line); }
.target-label { font-weight: 700; margin-bottom: 6px; }
.chips { display: flex; flex-wrap: wrap; gap: 6px; max-height: 110px; overflow: auto; }
.chip { padding: 3px 8px; border-radius: 5px; background: #eef2f7; font-family: monospace; overflow-wrap: anywhere; }
.chip.good { color: #195c40; background: #d8f1e6; }
.chip.bad { color: #8a3427; background: #ffe2dc; }
.toolbar, .editor-actions { display: flex; align-items: center; flex-wrap: wrap; gap: 7px; }
.toolbar form, .editor-actions form { margin: 0; }
.stats { display: grid; grid-template-columns: repeat(3, minmax(0, 1fr)); gap: 8px; margin-top: 10px; }
.stat { padding: 10px; border: 1px solid var(--line); border-radius: 8px; background: white; }
.stat small, .stat strong span { color: var(--muted); font-size: 12px; }
.stat strong { display: block; font-size: 21px; }
.stat strong span { margin-left: 4px; }
.editor, .code {
    display: block;
    width: 100%;
    height: 235px;
    padding: 12px 0;
    border: 0;
    background: #182a47;
    color: #edf4ff;
    font: 14px/1.7 ui-monospace, Consolas, monospace;
}
.editor { padding: 12px 15px; resize: vertical; outline-offset: -2px; }
.editor::placeholder { color: #afc0db; }
.code { overflow: auto; }
.code-line { display: flex; padding: 2px 12px; gap: 12px; white-space: pre-wrap; overflow-wrap: anywhere; }
.line-no { width: 32px; flex: none; text-align: right; color: #b7c8e1; }
.code-text { min-width: 0; }
.code-line.current, .code-line.error { border-left: 4px solid #92b8ff; padding-left: 8px; background: #2b4e86; }
.code-line.error { border-color: #ffb18b; background: #6b373c; }
.editor-hint, .help, .empty-hint { color: var(--muted); font-size: 13px; }
.code .empty-hint { color: #b7c8e1; }
.empty-hint { text-align: center; }
.help, .notice, .result { margin-top: 12px; border: 1px solid var(--line); border-radius: 8px; padding: 11px 14px; background: white; }
.help summary { cursor: pointer; color: var(--ink); font-weight: 650; }
.help dl { display: grid; grid-template-columns: max-content 1fr; gap: 4px 12px; }
.help dd { margin: 0; }
.notice { overflow-wrap: anywhere; }
.notice.error, .result.fail { color: #883426; background: #fff0eb; border-color: #f2b9aa; }
.result { color: #17523c; background: #e8f8ef; border-color: #b9decb; }
.result p { margin: 4px 0 8px; }
.upload { display: flex; align-items: center; flex-wrap: wrap; gap: 8px; }
.upload input { width: min(100%, 220px); color: var(--muted); font-size: 13px; }
.export { text-decoration: none; }
.speed { padding: 7px 4px; border: 1px solid var(--line); border-radius: 6px; background: white; color: var(--ink); }
@media (max-width: 820px) {
    .workbench { grid-template-columns: minmax(0, 1fr); }
    .sidebar { gap: 8px; }
    .nav { order: 1; flex-basis: 100%; }
    .sidebar-foot { margin-left: auto; }
}
@media (max-width: 480px) {
    .main { padding: 14px 12px 24px; }
    .sidebar { padding-inline: 12px; }
    .welcome { align-items: start; flex-direction: column; }
    .board { grid-template-columns: 61px minmax(0, 1fr) 61px; padding: 8px; gap: 6px; }
    .belt-label, .belt-label span { font-size: 11px; }
    .robot { width: 108px; }
}
)CSS";
