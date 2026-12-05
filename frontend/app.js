// BookReplay Live Terminal Client
const SESSION_KEY = "bookreplay_session_id";
const LANG_KEY = "bookreplay_lang";
const NOTICE_SEEN_KEY = "bookreplay_notice_seen";

let sessionId = localStorage.getItem(SESSION_KEY);
if (!sessionId || !/^[a-zA-Z0-9_-]{1,48}$/.test(sessionId)) {
  sessionId = "sess_" + Math.random().toString(36).slice(2, 10);
  localStorage.setItem(SESSION_KEY, sessionId);
}

let currentLang = localStorage.getItem(LANG_KEY) === "ko" ? "ko" : "en";
let currentSideIsBuy = true;
let replayMixedMode = false;
let serverMode = "prod";
let serverLimits = {
  max_events: 500000,
  large_threshold: 50000,
  large_max_cancel_pct: 5,
  small_max_cancel_pct: 40,
  small_max_cancels: 20000,
  monthly_budget_usd: 10,
};
let latestSnapshot = null;
let toastTimer = null;
let writeBusy = false;
let replayInFlight = false;
let replayCooldownUntil = 0;
let replayCooldownTimer = null;

const I18N = {
  ko: {
    brandSub: "가상 종목 · C++20 가격-시간 우선순위 매칭 엔진",
    btnSeed: "초기화",
    btnSeedTitle: "기본 호가창 상태로 되돌리기",
    btnClear: "비우기",
    btnClearTitle: "모든 호가와 대기 주문 비우기",
    titleOrderEntry: "주문 넣기",
    subOrderEntry: "Order Entry",
    hintClickPrice: "호가 클릭 시 자동 입력",
    tabBuy: "매수 · BUY",
    tabSell: "매도 · SELL",
    lblPrice: "가격 (틱)",
    lblQty: "수량",
    lblNotional: "예상 체결 금액",
    submitBuy: "매수 주문 넣기",
    submitSell: "매도 주문 넣기",
    titleReplay: "시장 리플레이",
    subReplay: "500K Mock",
    policyProd:
      "서버에 준비된 50만 건 테스트 데이터에서 실행 건수만 골라 C++20 엔진 성능을 확인합니다. (50K 초과 시 취소 ≤5%, 50K 이하 시 최대 2만 건)",
    policyDev:
      "DEV 모드: 50만 건 테스트 데이터에서 취소 비율 0~50%까지 제한 없이 실행할 수 있습니다.",
    modeMatch: "순수 매칭 (취소 0%)",
    modeMixed: "취소 포함 (O(N) 비교)",
    lblReplayEvents: "실행 건수",
    lblReplayCancel: "취소 비율 (%)",
    capDev: "DEV 최대 50%",
    capLarge: (pct) => `>50K 제한: 최대 ${pct}%`,
    capSmall: (cnt, pct) => `≤50K 제한: 최대 ${fmtNum(cnt)}건 (${pct}%)`,
    btnRunReplay: "⚡ Mock 데이터 실행",
    titleActiveOrders: "대기 주문",
    subActiveOrders: "Active Orders",
    emptyActiveOrders: "현재 호가창에 대기 중인 주문이 없습니다.",
    btnCancelOrder: "취소",
    titleLadder: "호가창",
    subLadder: "BKRX Top 12",
    levelsSummary: (b, a) => `매수 ${b} · 매도 ${a} 호가`,
    colPrice: "가격 (틱)",
    colQty: "잔량",
    colOrders: "주문수",
    rowTitle: "클릭해서 주문 가격 입력",
    noSpread: "스프레드 없음",
    waitingQuotes: "호가 대기 중",
    emptyAsks: "매도(Ask) 호가가 비어 있습니다.",
    emptyBids: "매수(Bid) 호가가 비어 있습니다.",
    titleTelemetry: "엔진 성능",
    subTelemetry: "C++20 -O2",
    lblBaseMatch: "기준 성능 · 500K 순수 매칭",
    lblBaseMixed: "기준 성능 · 50K 혼합 (취소 25%)",
    emptyTelemetry:
      "왼쪽에서 실행 건수를 선택해 Mock 데이터를 돌리면, 처리량(ops/sec)과 add_order vs cancel_order의 지연 분포(p50·p95·p99)를 바로 확인할 수 있습니다.",
    kpiEvents: "실행 건수",
    kpiTrades: "체결 건수",
    kpiWall: "소요 시간",
    addZero: "0건 (취소 전용)",
    cancelZero: "0건 (순수 매칭 모드)",
    calloutMixed: (cnt, cxlP99, addP99, ratio) =>
      `실측 결과: cancel_order(${cnt}건) p99(${cxlP99})가 add_order p99(${addP99})보다 ${ratio}배 느립니다. (v1 O(N) 선형 탐색 병목)`,
    calloutMatch: (cnt, wallMs, ops) =>
      `순수 매칭 성능: ${cnt}건을 ${wallMs} ms 만에 처리했습니다. (${ops} ops/sec)`,
    calloutManualMatch: (cnt, wallMs, ops) =>
      `실시간 수동 주문 ${cnt}건 누적 · 엔진 처리 시간 ${wallMs} ms (${ops} ops/sec)`,
    calloutManualCancelOnly: (cnt, p99) =>
      `실시간 수동 취소 ${cnt}건 누적 · cancel_order p99 ${p99}`,
    replayRunningBtn: "⏳ 실행 중...",
    replayCooldownBtn: (sec) => `⏳ 쿨다운 (${sec}초)`,
    lblDistTitle: "실측 지연 분포 (% 밀도 · 로그 축)",
    titleTape: "실시간 체결",
    subTape: "Trade Tape",
    tradesBadge: (n) => `${fmtNum(n)}건`,
    colTapeSide: "구분",
    colTapePrice: "체결가",
    colTapeQty: "수량",
    emptyTape: "아직 체결된 주문이 없습니다. 반대 호가 가격으로 주문을 넣어보세요.",
    toastOrderFilled: (oid, cnt, lat) => `주문 #${oid} 체결 ${cnt}건 완료 (${lat})`,
    toastOrderResting: (oid, lat) => `주문 #${oid} 호가창에 등록됨 (${lat})`,
    toastOrderFail: (msg) => `주문 실패: ${msg}`,
    toastCancelOk: (oid, lat) => `주문 #${oid} 취소 완료 (${lat})`,
    toastCancelMiss: (oid) => `주문 #${oid}은 이미 체결되었거나 없습니다`,
    toastCancelFail: (msg) => `취소 실패: ${msg}`,
    toastReplayRunning: (n) => `50만 Mock 풀에서 ${n}건 실행 중...`,
    toastReplayDone: (clamped, ops) =>
      `리플레이 완료${clamped ? " (안전 상한 적용)" : ""}: ${ops} ops/sec`,
    toastReplayCooldown: "요청이 너무 빠릅니다. 1.5초 후 다시 실행해 주세요.",
    toastReplayFail: (msg) => `리플레이 실패: ${msg}`,
    toastSeedDone: "기본 호가창으로 초기화했습니다.",
    toastSeedFail: (msg) => `초기화 실패: ${msg}`,
    toastClearDone: "호가창을 모두 비웠습니다.",
    toastClearFail: (msg) => `비우기 실패: ${msg}`,
    toastConnectFail: (msg) => `서버 연결 실패: ${msg}`,
    btnLimits: "이용 제한 · $10/mo",
    bannerText: (usd) =>
      `⚠️ 본 라이브 엔진 서버는 Railway 월 $${usd} 하드 리밋으로 운영됩니다. 월간 한도 도달 또는 유휴 슬립 시 서버가 일시 정지되어 작동하지 않을 수 있습니다.`,
    bannerBtn: "제한 사항 보기",
    modalBadge: "데모 서버 안전 정책 · PROD",
    modalTitle: "BookReplay 이용 안내 및 서버 제한",
    modalAlert: (usd) =>
      `<strong>월 $${usd} 예산 상한 (Monthly Hard Limit)</strong><br/>본 서버는 과금 폭탄을 막기 위해 월 $${usd} 하드 캡과 자동 슬립(App Sleep)이 걸려 있습니다. 월 한도를 소진하면 해당 월 말까지 서버가 자동 중지되어 접속이 되지 않을 수 있습니다.`,
    modalRules: (lim) => [
      `<strong>1) 50만 고정 Mock 데이터 전용:</strong> 외부·개인 주문 데이터 업로드는 차단되어 있으며, 서버에 내장된 최대 ${fmtNum(lim.max_events)}건 테스트 데이터에서 실행 건수만 선택해 테스트할 수 있습니다.`,
      `<strong>2) Cancel 비중 하드 리밋 (v1 O(N) 보호):</strong> ${fmtNum(lim.large_threshold)}건 초과 시 취소 비율 최대 <strong>${lim.large_max_cancel_pct}%</strong>, ${fmtNum(lim.large_threshold)}건 이하에서는 취소 최대 <strong>${fmtNum(lim.small_max_cancels)}건 (${lim.small_max_cancel_pct}%)</strong>까지만 허용됩니다.`,
      `<strong>3) 클라이언트당 1개 오더북:</strong> 1개 클라이언트(IP)당 하나의 독립 오더북만 할당되며 10분 미사용 시 자동 정리됩니다.`,
      `<strong>4) 요청 속도 제한 (Rate Limit):</strong> 리플레이는 1.5초 쿨다운(전역 분당 20회), 단건 주문·취소·초기화는 10초당 60회로 제한됩니다.`,
    ],
    modalConfirm: "확인하고 시작하기",
  },
  en: {
    brandSub: "Mock Equity · C++20 Price-Time Priority Matching Engine",
    btnSeed: "Reset Book",
    btnSeedTitle: "Restore initial seeded order book",
    btnClear: "Clear",
    btnClearTitle: "Remove all resting orders",
    titleOrderEntry: "Order Entry",
    subOrderEntry: "BKRX",
    hintClickPrice: "Click ladder to fill price",
    tabBuy: "BUY",
    tabSell: "SELL",
    lblPrice: "Price (Ticks)",
    lblQty: "Quantity",
    lblNotional: "Est. Notional",
    submitBuy: "Place Buy Order",
    submitSell: "Place Sell Order",
    titleReplay: "Market Replay",
    subReplay: "500K Mock",
    policyProd:
      "Choose how many events to run from a fixed 500K mock dataset to benchmark the C++20 engine. (Prod guard: ≤5% cancels above 50K, max 20K cancels at ≤50K)",
    policyDev:
      "DEV mode: Unrestricted replay across the 500K mock dataset (0–50% cancel ratio).",
    modeMatch: "Match Only (0% Cancel)",
    modeMixed: "Mixed (With Cancels)",
    lblReplayEvents: "Event Count",
    lblReplayCancel: "Cancel Ratio (%)",
    capDev: "DEV max 50%",
    capLarge: (pct) => `>50K cap: max ${pct}%`,
    capSmall: (cnt, pct) => `≤50K cap: max ${fmtNum(cnt)} (${pct}%)`,
    btnRunReplay: "⚡ Run Mock Replay",
    titleActiveOrders: "Active Orders",
    subActiveOrders: "Resting",
    emptyActiveOrders: "No resting orders on the book.",
    btnCancelOrder: "Cancel",
    titleLadder: "Order Book",
    subLadder: "BKRX Top 12",
    levelsSummary: (b, a) => `${b} Bids · ${a} Asks`,
    colPrice: "PRICE (TICKS)",
    colQty: "TOTAL QTY",
    colOrders: "ORDERS",
    rowTitle: "Click to fill order price",
    noSpread: "NO SPREAD",
    waitingQuotes: "Waiting for quotes",
    emptyAsks: "No resting ask levels.",
    emptyBids: "No resting bid levels.",
    titleTelemetry: "Engine Performance",
    subTelemetry: "C++20 -O2",
    lblBaseMatch: "BASELINE · 500K MATCH",
    lblBaseMixed: "BASELINE · 50K MIXED (25% CXL)",
    emptyTelemetry:
      "Pick an event count on the left to measure live throughput (ops/sec) and compare add_order vs cancel_order latency (p50, p95, p99).",
    kpiEvents: "EVENTS",
    kpiTrades: "TRADES",
    kpiWall: "WALL TIME",
    addZero: "0 orders (Cancel-only)",
    cancelZero: "0 cancels (Match-only)",
    calloutMixed: (cnt, cxlP99, addP99, ratio) =>
      `Measured bottleneck: cancel_order (${cnt} events) p99 (${cxlP99}) is ${ratio}x slower than add_order p99 (${addP99}) due to v1's O(N) scan.`,
    calloutMatch: (cnt, wallMs, ops) =>
      `Pure matching throughput: processed ${cnt} events in ${wallMs} ms (${ops} ops/sec).`,
    calloutManualMatch: (cnt, wallMs, ops) =>
      `Live manual session: ${cnt} orders processed in ${wallMs} ms (${ops} ops/sec).`,
    calloutManualCancelOnly: (cnt, p99) =>
      `Live manual cancellations: ${cnt} cancels tracked (p99 ${p99}).`,
    replayRunningBtn: "⏳ Running...",
    replayCooldownBtn: (sec) => `⏳ Cooldown (${sec}s)`,
    lblDistTitle: "Latency Distribution (% Density · Log Scale)",
    titleTape: "Trade Tape",
    subTape: "Live Fills",
    tradesBadge: (n) => `${fmtNum(n)} trades`,
    colTapeSide: "SIDE",
    colTapePrice: "PRICE",
    colTapeQty: "QTY",
    emptyTape: "No trades yet. Submit an order that crosses the opposite quote.",
    toastOrderFilled: (oid, cnt, lat) => `Order #${oid} filled (${cnt} trades in ${lat})`,
    toastOrderResting: (oid, lat) => `Order #${oid} resting on book (${lat})`,
    toastOrderFail: (msg) => `Order failed: ${msg}`,
    toastCancelOk: (oid, lat) => `Cancelled order #${oid} (${lat})`,
    toastCancelMiss: (oid) => `Order #${oid} already filled or not found`,
    toastCancelFail: (msg) => `Cancel failed: ${msg}`,
    toastReplayRunning: (n) => `Running ${n} events from 500K mock pool...`,
    toastReplayDone: (clamped, ops) =>
      `Replay complete${clamped ? " (prod cap applied)" : ""}: ${ops} ops/sec`,
    toastReplayCooldown: "Cooldown active. Please wait 1.5s before re-running.",
    toastReplayFail: (msg) => `Replay failed: ${msg}`,
    toastSeedDone: "Order book reset to initial depth.",
    toastSeedFail: (msg) => `Reset failed: ${msg}`,
    toastClearDone: "Cleared all resting orders.",
    toastClearFail: (msg) => `Clear failed: ${msg}`,
    toastConnectFail: (msg) => `Server connection failed: ${msg}`,
    btnLimits: "Limits · $10/mo",
    bannerText: (usd) =>
      `⚠️ This live engine server runs under a $${usd}/mo Railway hard limit. It may pause and stop responding if the monthly cap is reached or during idle sleep.`,
    bannerBtn: "View Limits",
    modalBadge: "LIVE SERVER GUARDRAILS · PROD",
    modalTitle: "BookReplay Limits & Budget Notice",
    modalAlert: (usd) =>
      `<strong>$${usd} Monthly Hard Spend Limit</strong><br/>To prevent runaway hosting bills, this demo server enforces a strict $${usd}/month Railway hard cap and idle App Sleeping. If the monthly budget is exhausted, the server automatically pauses until the next billing cycle.`,
    modalRules: (lim) => [
      `<strong>1) Fixed 500K Mock Dataset Only:</strong> Custom user dataset uploads are disabled. You can only choose how many events (up to ${fmtNum(lim.max_events)}) to replay from the built-in mock pool.`,
      `<strong>2) Cancel Ratio Hard Cap (v1 O(N) Guard):</strong> Above ${fmtNum(lim.large_threshold)} events, cancels are capped at <strong>${lim.large_max_cancel_pct}%</strong>. At or below ${fmtNum(lim.large_threshold)} events, cancels are capped at <strong>${fmtNum(lim.small_max_cancels)} (${lim.small_max_cancel_pct}%)</strong>.`,
      `<strong>3) One Order Book per Client:</strong> Each client IP holds a single isolated OrderBookV1 instance, automatically cleaned up after 10 minutes of inactivity.`,
      `<strong>4) Rate Limits:</strong> Mock replay has a 1.5s cooldown (20/min global cap); order, cancel, and reset calls are capped at 60 ops per 10s.`,
    ],
    modalConfirm: "Got it, Start",
  },
};

const el = {
  langKo: document.getElementById("lang-ko"),
  langEn: document.getElementById("lang-en"),
  brandSub: document.getElementById("brand-sub"),
  engineModeBadge: document.getElementById("engine-mode-badge"),
  topBestBid: document.getElementById("top-best-bid"),
  topBestAsk: document.getElementById("top-best-ask"),
  topSpread: document.getElementById("top-spread"),
  topLastAdd: document.getElementById("top-last-add"),
  titleOrderEntry: document.getElementById("title-order-entry"),
  subOrderEntry: document.getElementById("sub-order-entry"),
  hintClickPrice: document.getElementById("hint-click-price"),
  tabBuy: document.getElementById("tab-buy"),
  tabSell: document.getElementById("tab-sell"),
  lblPrice: document.getElementById("lbl-price"),
  lblQty: document.getElementById("lbl-qty"),
  lblNotional: document.getElementById("lbl-notional"),
  orderForm: document.getElementById("order-form"),
  inputPrice: document.getElementById("input-price"),
  inputQty: document.getElementById("input-qty"),
  priceDollar: document.getElementById("price-dollar-preview"),
  notionalPreview: document.getElementById("notional-preview"),
  btnSubmit: document.getElementById("btn-submit-order"),
  btnSeed: document.getElementById("btn-seed"),
  btnClear: document.getElementById("btn-clear"),
  titleReplay: document.getElementById("title-replay"),
  subReplay: document.getElementById("sub-replay"),
  replayPolicyDesc: document.getElementById("replay-policy-desc"),
  replayModeMatch: document.getElementById("replay-mode-match"),
  replayModeMixed: document.getElementById("replay-mode-mixed"),
  lblReplayEvents: document.getElementById("lbl-replay-events"),
  inputReplayEvents: document.getElementById("input-replay-events"),
  cancelPctGroup: document.getElementById("cancel-pct-group"),
  lblReplayCancel: document.getElementById("lbl-replay-cancel"),
  inputReplayCancel: document.getElementById("input-replay-cancel"),
  cancelCapHint: document.getElementById("cancel-cap-hint"),
  btnRunReplay: document.getElementById("btn-run-replay"),
  titleActiveOrders: document.getElementById("title-active-orders"),
  subActiveOrders: document.getElementById("sub-active-orders"),
  activeCount: document.getElementById("active-count-badge"),
  activeList: document.getElementById("active-orders-list"),
  titleLadder: document.getElementById("title-ladder"),
  subLadder: document.getElementById("sub-ladder"),
  colPrice: document.getElementById("col-price"),
  colQty: document.getElementById("col-qty"),
  colOrders: document.getElementById("col-orders"),
  asksContainer: document.getElementById("asks-container"),
  bidsContainer: document.getElementById("bids-container"),
  levelsSummary: document.getElementById("levels-summary"),
  ladderSpreadVal: document.getElementById("ladder-spread-val"),
  ladderSpreadTicks: document.getElementById("ladder-spread-ticks"),
  titleTelemetry: document.getElementById("title-telemetry"),
  subTelemetry: document.getElementById("sub-telemetry"),
  lblBaseMatch: document.getElementById("lbl-base-match"),
  lblBaseMixed: document.getElementById("lbl-base-mixed"),
  baseMatchOps: document.getElementById("base-match-ops"),
  baseMatchLat: document.getElementById("base-match-lat"),
  baseMixedOps: document.getElementById("base-mixed-ops"),
  baseMixedLat: document.getElementById("base-mixed-lat"),
  lblKpiEvents: document.getElementById("lbl-kpi-events"),
  lblKpiTrades: document.getElementById("lbl-kpi-trades"),
  lblKpiWall: document.getElementById("lbl-kpi-wall"),
  telThroughput: document.getElementById("telemetry-throughput"),
  telEmpty: document.getElementById("telemetry-empty"),
  telBody: document.getElementById("telemetry-body"),
  telEvents: document.getElementById("tel-events"),
  telTrades: document.getElementById("tel-trades"),
  telWall: document.getElementById("tel-wall"),
  telAddNums: document.getElementById("tel-add-nums"),
  telCancelNums: document.getElementById("tel-cancel-nums"),
  barAddP99: document.getElementById("bar-add-p99"),
  barCancelP99: document.getElementById("bar-cancel-p99"),
  lblDistTitle: document.getElementById("lbl-dist-title"),
  legendCancelItem: document.getElementById("legend-cancel-item"),
  latencyDistSvg: document.getElementById("latency-dist-svg"),
  bottleneckCallout: document.getElementById("bottleneck-callout"),
  titleTape: document.getElementById("title-tape"),
  subTape: document.getElementById("sub-tape"),
  colTapeSide: document.getElementById("col-tape-side"),
  colTapePrice: document.getElementById("col-tape-price"),
  colTapeQty: document.getElementById("col-tape-qty"),
  tradeTape: document.getElementById("trade-tape"),
  totalTradesBadge: document.getElementById("total-trades-badge"),
  btnLimits: document.getElementById("btn-limits"),
  budgetBannerText: document.getElementById("budget-banner-text"),
  btnOpenLimitsLink: document.getElementById("btn-open-limits-link"),
  limitsModal: document.getElementById("limits-modal"),
  modalBadge: document.getElementById("modal-badge"),
  modalTitle: document.getElementById("modal-title"),
  modalBudgetAlert: document.getElementById("modal-budget-alert"),
  modalRulesList: document.getElementById("modal-rules-list"),
  btnCloseModal: document.getElementById("btn-close-modal"),
  btnConfirmModal: document.getElementById("btn-confirm-modal"),
  toast: document.getElementById("toast"),
};

function t() {
  return I18N[currentLang];
}

function fmtDollars(ticks) {
  return "$" + (ticks / 100).toFixed(2);
}

function fmtNum(n) {
  return Number(n).toLocaleString("en-US");
}

function fmtOps(ops) {
  if (ops >= 1_000_000) return (ops / 1_000_000).toFixed(2) + "M ops/s";
  if (ops >= 1_000) return Math.round(ops / 1_000).toLocaleString("en-US") + "K ops/s";
  return Math.round(ops) + " ops/s";
}

function fmtNs(ns) {
  if (ns >= 1000) return (ns / 1000).toFixed(2) + " µs";
  return Math.round(ns) + " ns";
}

function showToast(msg) {
  el.toast.textContent = msg;
  el.toast.classList.remove("hidden");
  if (toastTimer) clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.toast.classList.add("hidden"), 3000);
}

async function api(path, method = "GET", payload = null) {
  const opts = {
    method,
    headers: {
      "X-Session-Id": sessionId,
      ...(payload ? { "Content-Type": "application/json" } : {}),
    },
    ...(payload ? { body: JSON.stringify(payload) } : {}),
  };
  const res = await fetch(path, opts);
  const data = await res.json().catch(() => ({}));
  if (!res.ok) {
    const err = new Error(data.error || `HTTP ${res.status}`);
    err.code = data.code || "";
    throw err;
  }
  return data;
}

function applyStaticTranslations() {
  const L = t();
  document.documentElement.lang = currentLang;
  el.langKo.classList.toggle("active", currentLang === "ko");
  el.langEn.classList.toggle("active", currentLang === "en");

  el.brandSub.textContent = L.brandSub;
  el.btnSeed.textContent = L.btnSeed;
  el.btnSeed.title = L.btnSeedTitle;
  el.btnClear.textContent = L.btnClear;
  el.btnClear.title = L.btnClearTitle;

  el.titleOrderEntry.textContent = L.titleOrderEntry;
  el.subOrderEntry.textContent = currentLang === "ko" ? L.subOrderEntry : "";
  el.hintClickPrice.textContent = L.hintClickPrice;
  el.tabBuy.textContent = L.tabBuy;
  el.tabSell.textContent = L.tabSell;
  el.lblPrice.textContent = L.lblPrice;
  el.lblQty.textContent = L.lblQty;
  el.lblNotional.textContent = L.lblNotional;

  el.titleReplay.textContent = L.titleReplay;
  el.subReplay.textContent = L.subReplay;
  el.replayModeMatch.textContent = L.modeMatch;
  el.replayModeMixed.textContent = L.modeMixed;
  el.lblReplayEvents.textContent = L.lblReplayEvents;
  el.lblReplayCancel.textContent = L.lblReplayCancel;
  syncReplayButtonState();

  el.titleActiveOrders.textContent = L.titleActiveOrders;
  el.subActiveOrders.textContent = currentLang === "ko" ? L.subActiveOrders : "";

  el.titleLadder.textContent = L.titleLadder;
  el.subLadder.textContent = L.subLadder;
  el.colPrice.textContent = L.colPrice;
  el.colQty.textContent = L.colQty;
  el.colOrders.textContent = L.colOrders;

  el.titleTelemetry.textContent = L.titleTelemetry;
  el.subTelemetry.textContent = L.subTelemetry;
  el.lblBaseMatch.textContent = L.lblBaseMatch;
  el.lblBaseMixed.textContent = L.lblBaseMixed;
  el.telEmpty.textContent = L.emptyTelemetry;
  el.lblKpiEvents.textContent = L.kpiEvents;
  el.lblKpiTrades.textContent = L.kpiTrades;
  el.lblKpiWall.textContent = L.kpiWall;
  el.lblDistTitle.textContent = L.lblDistTitle;

  el.titleTape.textContent = L.titleTape;
  el.subTape.textContent = currentLang === "ko" ? L.subTape : "";
  el.colTapeSide.textContent = L.colTapeSide;
  el.colTapePrice.textContent = L.colTapePrice;
  el.colTapeQty.textContent = L.colTapeQty;

  syncBudgetNoticeUI();
  setSide(currentSideIsBuy);
  syncReplayPolicyUI();
}

function syncBudgetNoticeUI() {
  const L = t();
  const usd = serverLimits.monthly_budget_usd || 10;
  el.btnLimits.textContent = L.btnLimits;
  el.budgetBannerText.textContent = L.bannerText(usd);
  el.btnOpenLimitsLink.textContent = L.bannerBtn;
  el.modalBadge.textContent = L.modalBadge.replace("PROD", serverMode.toUpperCase());
  el.modalTitle.textContent = L.modalTitle;
  el.modalBudgetAlert.innerHTML = L.modalAlert(usd);
  el.modalRulesList.innerHTML = L.modalRules(serverLimits)
    .map((item) => `<li>${item}</li>`)
    .join("");
  el.btnConfirmModal.textContent = L.modalConfirm;
}

function openLimitsModal() {
  el.limitsModal.classList.remove("hidden");
}

function closeLimitsModal() {
  el.limitsModal.classList.add("hidden");
  sessionStorage.setItem(NOTICE_SEEN_KEY, "1");
}

function setLanguage(lang) {
  currentLang = lang === "en" ? "en" : "ko";
  localStorage.setItem(LANG_KEY, currentLang);
  applyStaticTranslations();
  if (latestSnapshot) renderSnapshot(latestSnapshot);
}

function updateNotionalPreview() {
  const price = parseInt(el.inputPrice.value, 10) || 0;
  const qty = parseInt(el.inputQty.value, 10) || 0;
  el.priceDollar.textContent = fmtDollars(price);
  el.notionalPreview.textContent = fmtDollars(price * qty);
}

function setSide(isBuy) {
  currentSideIsBuy = isBuy;
  const L = t();
  if (isBuy) {
    el.tabBuy.className = "side-btn active-buy";
    el.tabSell.className = "side-btn";
    el.btnSubmit.className = "primary-cta buy-cta";
    el.btnSubmit.textContent = L.submitBuy;
  } else {
    el.tabBuy.className = "side-btn";
    el.tabSell.className = "side-btn active-sell";
    el.btnSubmit.className = "primary-cta sell-cta";
    el.btnSubmit.textContent = L.submitSell;
  }
}

function syncReplayPolicyUI() {
  const L = t();
  const events = Math.min(
    serverLimits.max_events,
    Math.max(100, parseInt(el.inputReplayEvents.value, 10) || 50000)
  );
  if (replayMixedMode) {
    el.replayModeMatch.classList.remove("active");
    el.replayModeMixed.classList.add("active");
    el.cancelPctGroup.classList.remove("hidden");
  } else {
    el.replayModeMatch.classList.add("active");
    el.replayModeMixed.classList.remove("active");
    el.cancelPctGroup.classList.add("hidden");
  }

  if (serverMode === "dev") {
    el.replayPolicyDesc.textContent = L.policyDev;
    el.inputReplayCancel.max = 50;
    el.cancelCapHint.textContent = L.capDev;
  } else {
    el.replayPolicyDesc.textContent = L.policyProd;
    if (events > serverLimits.large_threshold) {
      el.inputReplayCancel.max = serverLimits.large_max_cancel_pct;
      if (parseInt(el.inputReplayCancel.value, 10) > serverLimits.large_max_cancel_pct) {
        el.inputReplayCancel.value = serverLimits.large_max_cancel_pct;
      }
      el.cancelCapHint.textContent = L.capLarge(serverLimits.large_max_cancel_pct);
    } else {
      el.inputReplayCancel.max = serverLimits.small_max_cancel_pct;
      if (parseInt(el.inputReplayCancel.value, 10) > serverLimits.small_max_cancel_pct) {
        el.inputReplayCancel.value = serverLimits.small_max_cancel_pct;
      }
      el.cancelCapHint.textContent = L.capSmall(
        serverLimits.small_max_cancels,
        serverLimits.small_max_cancel_pct
      );
    }
  }
}

function buildSmoothDensityPath(pts, baselineY) {
  if (pts.length === 0) return { line: "", area: "" };
  let line = `M ${pts[0].x.toFixed(1)} ${pts[0].y.toFixed(1)}`;
  for (let i = 0; i < pts.length - 1; i++) {
    const p0 = pts[i];
    const p1 = pts[i + 1];
    const dx = (p1.x - p0.x) * 0.5;
    line += ` C ${(p0.x + dx).toFixed(1)} ${p0.y.toFixed(1)}, ${(p1.x - dx).toFixed(1)} ${p1.y.toFixed(1)}, ${p1.x.toFixed(1)} ${p1.y.toFixed(1)}`;
  }
  const area = `${line} L ${pts[pts.length - 1].x.toFixed(1)} ${baselineY} L ${pts[0].x.toFixed(1)} ${baselineY} Z`;
  return { line, area };
}

function renderLatencyDistribution(addStats, cancelStats) {
  const addHist = Array.isArray(addStats?.hist) ? addStats.hist : [];
  const cancelHist = Array.isArray(cancelStats?.hist) ? cancelStats.hist : [];
  const hasAdd = (addStats?.count || 0) > 0 && addHist.length === 10;
  const hasCancel = (cancelStats?.count || 0) > 0 && cancelHist.length === 10;
  el.legendCancelItem.classList.toggle("hidden", !hasCancel);

  if (!hasAdd && !hasCancel) {
    el.latencyDistSvg.innerHTML = "";
    return;
  }

  const addSum = Math.max(1, addHist.reduce((a, b) => a + b, 0));
  const cancelSum = Math.max(1, cancelHist.reduce((a, b) => a + b, 0));
  const addPct = hasAdd ? addHist.map((v) => v / addSum) : [];
  const cancelPct = hasCancel ? cancelHist.map((v) => v / cancelSum) : [];
  const maxPct = Math.max(0.05, ...addPct, ...cancelPct);

  const leftX = 12;
  const rightX = 348;
  const topY = 12;
  const baseY = 98;
  const spanY = baseY - topY;
  const stepX = (rightX - leftX) / 9;

  const toPts = (arr) =>
    arr.map((p, i) => ({
      x: leftX + i * stepX,
      y: baseY - (p / maxPct) * spanY,
      p,
    }));

  const addPts = hasAdd ? toPts(addPct) : [];
  const addPath = hasAdd ? buildSmoothDensityPath(addPts, baseY) : null;
  const cancelPts = hasCancel ? toPts(cancelPct) : [];
  const cancelPath = hasCancel ? buildSmoothDensityPath(cancelPts, baseY) : null;

  const gridLines = [0.25, 0.5, 0.75]
    .map((f) => {
      const gy = (baseY - f * spanY).toFixed(1);
      return `<line x1="${leftX}" y1="${gy}" x2="${rightX}" y2="${gy}" stroke="rgba(255,255,255,0.06)" stroke-dasharray="3 3" />`;
    })
    .join("");

  const dots = (pts, color) =>
    pts
      .filter((pt) => pt.p > 0.015)
      .map(
        (pt) =>
          `<circle cx="${pt.x.toFixed(1)}" cy="${pt.y.toFixed(1)}" r="2.4" fill="${color}" />`
      )
      .join("");

  el.latencyDistSvg.innerHTML = `
    <defs>
      <linearGradient id="dist-add-grad" x1="0" y1="0" x2="0" y2="1">
        <stop offset="0%" stop-color="#10b981" stop-opacity="0.38" />
        <stop offset="100%" stop-color="#10b981" stop-opacity="0.02" />
      </linearGradient>
      <linearGradient id="dist-cxl-grad" x1="0" y1="0" x2="0" y2="1">
        <stop offset="0%" stop-color="#f04452" stop-opacity="0.38" />
        <stop offset="100%" stop-color="#f04452" stop-opacity="0.02" />
      </linearGradient>
    </defs>
    ${gridLines}
    <line x1="${leftX}" y1="${baseY}" x2="${rightX}" y2="${baseY}" stroke="rgba(255,255,255,0.14)" />
    ${
      addPath
        ? `<path d="${addPath.area}" fill="url(#dist-add-grad)" />
           <path d="${addPath.line}" fill="none" stroke="#34d399" stroke-width="2" stroke-linecap="round" />
           ${dots(addPts, "#34d399")}`
        : ""
    }
    ${
      cancelPath
        ? `<path d="${cancelPath.area}" fill="url(#dist-cxl-grad)" />
           <path d="${cancelPath.line}" fill="none" stroke="#f87171" stroke-width="2" stroke-linecap="round" />
           ${dots(cancelPts, "#f87171")}`
        : ""
    }
  `;
}

function renderSnapshot(snap) {
  latestSnapshot = snap;
  const L = t();
  if (snap.mode) serverMode = snap.mode;
  if (snap.limits) serverLimits = snap.limits;
  el.engineModeBadge.innerHTML = `<span class="pulse-dot"></span>C++20 -O2 · V1 ${serverMode.toUpperCase()}`;
  syncBudgetNoticeUI();
  syncReplayPolicyUI();

  if (snap.engine_baseline) {
    const bm = snap.engine_baseline.match_500k;
    const bx = snap.engine_baseline.mixed_50k;
    if (bm) {
      el.baseMatchOps.textContent = fmtOps(bm.throughput_ops);
      el.baseMatchLat.textContent = `p50 ${fmtNs(bm.add.p50_ns)} · p99 ${fmtNs(bm.add.p99_ns)}`;
    }
    if (bx) {
      el.baseMixedOps.textContent = fmtOps(bx.throughput_ops);
      el.baseMixedLat.textContent = `add ${fmtNs(bx.add.p50_ns)} · cxl p99 ${fmtNs(bx.cancel.p99_ns)}`;
    }
  }

  // Top strip
  el.topBestBid.textContent = snap.best_bid !== null ? `${snap.best_bid} (${fmtDollars(snap.best_bid)})` : "--";
  el.topBestAsk.textContent = snap.best_ask !== null ? `${snap.best_ask} (${fmtDollars(snap.best_ask)})` : "--";
  el.topSpread.textContent = snap.spread !== null ? `${snap.spread} ticks` : "--";
  el.topLastAdd.textContent = snap.last_add_ns > 0 ? fmtNs(snap.last_add_ns) : "--";

  el.levelsSummary.textContent = L.levelsSummary(snap.bid_levels, snap.ask_levels);
  if (snap.spread !== null) {
    el.ladderSpreadVal.textContent = fmtDollars(snap.spread);
    el.ladderSpreadTicks.textContent = `${snap.spread} ticks`;
  } else {
    el.ladderSpreadVal.textContent = L.noSpread;
    el.ladderSpreadTicks.textContent = L.waitingQuotes;
  }

  const maxAskQty = Math.max(1, ...snap.asks.map((a) => a.qty));
  const maxBidQty = Math.max(1, ...snap.bids.map((b) => b.qty));
  const maxQty = Math.max(maxAskQty, maxBidQty);

  const asksSorted = [...snap.asks].reverse();
  el.asksContainer.innerHTML = asksSorted.length
    ? asksSorted
        .map((lvl) => {
          const pct = Math.max(4, Math.round((lvl.qty / maxQty) * 100));
          return `
            <div class="ladder-row mono" data-price="${lvl.price}" title="${L.rowTitle}">
              <div class="depth-bar ask-bar" style="width:${pct}%"></div>
              <span class="ask-text bold">${lvl.price} <small class="muted">(${fmtDollars(lvl.price)})</small></span>
              <span class="right bold">${fmtNum(lvl.qty)}</span>
              <span class="right muted">${lvl.orders}</span>
            </div>`;
        })
        .join("")
    : `<div class="empty-state">${L.emptyAsks}</div>`;

  el.bidsContainer.innerHTML = snap.bids.length
    ? snap.bids
        .map((lvl) => {
          const pct = Math.max(4, Math.round((lvl.qty / maxQty) * 100));
          return `
            <div class="ladder-row mono" data-price="${lvl.price}" title="${L.rowTitle}">
              <div class="depth-bar bid-bar" style="width:${pct}%"></div>
              <span class="bid-text bold">${lvl.price} <small class="muted">(${fmtDollars(lvl.price)})</small></span>
              <span class="right bold">${fmtNum(lvl.qty)}</span>
              <span class="right muted">${lvl.orders}</span>
            </div>`;
        })
        .join("")
    : `<div class="empty-state">${L.emptyBids}</div>`;

  document.querySelectorAll(".ladder-row").forEach((row) => {
    row.addEventListener("click", () => {
      el.inputPrice.value = row.dataset.price;
      updateNotionalPreview();
    });
  });

  // Active Orders
  el.activeCount.textContent = snap.active_orders.length;
  el.activeList.innerHTML = snap.active_orders.length
    ? snap.active_orders
        .map(
          (o) => `
          <div class="order-item">
            <div class="order-meta mono">
              <span class="side-tag ${o.is_buy ? "buy" : "sell"}">${o.is_buy ? "BUY" : "SELL"}</span>
              <span>#${o.order_id}</span>
              <span class="bold">${o.price}</span>
              <span class="muted">×${o.qty}</span>
            </div>
            <button class="cancel-btn" data-cancel-id="${o.order_id}">${L.btnCancelOrder}</button>
          </div>`
        )
        .join("")
    : `<div class="empty-state">${L.emptyActiveOrders}</div>`;

  document.querySelectorAll(".cancel-btn").forEach((btn) => {
    btn.disabled = writeBusy;
    btn.addEventListener("click", () => {
      const oid = parseInt(btn.dataset.cancelId, 10);
      runWriteAction(async () => {
        try {
          const res = await api("/api/cancel", "POST", { order_id: oid });
          renderSnapshot(res.snapshot);
          showToast(
            res.cancelled
              ? t().toastCancelOk(oid, fmtNs(res.elapsed_ns))
              : t().toastCancelMiss(oid)
          );
        } catch (err) {
          showToast(t().toastCancelFail(err.message));
        }
      });
    });
  });

  // Trade Tape
  el.totalTradesBadge.textContent = L.tradesBadge(snap.total_trades);
  el.tradeTape.innerHTML = snap.recent_trades.length
    ? snap.recent_trades
        .map(
          (tRow) => `
          <div class="tape-row mono">
            <span class="muted">#${tRow.seq}</span>
            <span class="${tRow.is_buy ? "bid-text" : "ask-text"} bold">${tRow.is_buy ? "BUY" : "SELL"}</span>
            <span class="right bold">${tRow.price}</span>
            <span class="right">${fmtNum(tRow.qty)}</span>
          </div>`
        )
        .join("")
    : `<div class="empty-state">${L.emptyTape}</div>`;

  // Live Replay Telemetry
  if (snap.replay) {
    const r = snap.replay;
    el.telEmpty.classList.add("hidden");
    el.telBody.classList.remove("hidden");

    el.telThroughput.textContent = `${fmtNum(Math.round(r.throughput_ops))} ops/sec`;
    el.telEvents.textContent = fmtNum(r.total_events);
    el.telTrades.textContent = fmtNum(r.total_trades);
    el.telWall.textContent = r.wall_ms < 1 ? `${r.wall_ms.toFixed(3)} ms` : `${r.wall_ms.toFixed(1)} ms`;

    const hasAdd = (r.add?.count || 0) > 0;
    const hasCancel = (r.cancel?.count || 0) > 0;

    el.telAddNums.textContent = hasAdd
      ? `p50 ${fmtNs(r.add.p50_ns)} · p95 ${fmtNs(r.add.p95_ns)} · p99 ${fmtNs(r.add.p99_ns)}`
      : L.addZero;

    if (hasAdd && hasCancel) {
      el.telCancelNums.textContent = `p50 ${fmtNs(r.cancel.p50_ns)} · p95 ${fmtNs(r.cancel.p95_ns)} · p99 ${fmtNs(r.cancel.p99_ns)}`;
      const maxP99 = Math.max(1, r.add.p99_ns, r.cancel.p99_ns);
      el.barAddP99.style.width = Math.max(3, Math.round((r.add.p99_ns / maxP99) * 100)) + "%";
      el.barCancelP99.style.width = Math.max(3, Math.round((r.cancel.p99_ns / maxP99) * 100)) + "%";
      const ratio = (r.cancel.p99_ns / Math.max(1, r.add.p99_ns)).toFixed(1);
      el.bottleneckCallout.textContent = L.calloutMixed(
        fmtNum(r.cancel.count),
        fmtNs(r.cancel.p99_ns),
        fmtNs(r.add.p99_ns),
        ratio
      );
    } else if (hasCancel) {
      el.telCancelNums.textContent = `p50 ${fmtNs(r.cancel.p50_ns)} · p95 ${fmtNs(r.cancel.p95_ns)} · p99 ${fmtNs(r.cancel.p99_ns)}`;
      el.barAddP99.style.width = "0%";
      el.barCancelP99.style.width = "18%";
      el.bottleneckCallout.textContent = L.calloutManualCancelOnly(
        fmtNum(r.cancel.count),
        fmtNs(r.cancel.p99_ns)
      );
    } else {
      el.telCancelNums.textContent = L.cancelZero;
      el.barAddP99.style.width = "18%";
      el.barCancelP99.style.width = "0%";
      const wallStr = r.wall_ms < 1 ? r.wall_ms.toFixed(3) : r.wall_ms.toFixed(1);
      el.bottleneckCallout.textContent = r.is_manual
        ? L.calloutManualMatch(
            fmtNum(r.total_events),
            wallStr,
            fmtNum(Math.round(r.throughput_ops))
          )
        : L.calloutMatch(
            fmtNum(r.total_events),
            wallStr,
            fmtNum(Math.round(r.throughput_ops))
          );
    }
    renderLatencyDistribution(r.add, r.cancel);
  } else {
    el.telThroughput.textContent = "-- ops/sec";
    el.telEmpty.classList.remove("hidden");
    el.telBody.classList.add("hidden");
  }
}

// Event bindings
el.langKo.addEventListener("click", () => setLanguage("ko"));
el.langEn.addEventListener("click", () => setLanguage("en"));
el.tabBuy.addEventListener("click", () => setSide(true));
el.tabSell.addEventListener("click", () => setSide(false));
el.inputPrice.addEventListener("input", updateNotionalPreview);
el.inputQty.addEventListener("input", updateNotionalPreview);

document.querySelectorAll(".mini-pill[data-qty]").forEach((pill) => {
  pill.addEventListener("click", () => {
    el.inputQty.value = pill.dataset.qty;
    updateNotionalPreview();
  });
});

el.replayModeMatch.addEventListener("click", () => {
  replayMixedMode = false;
  syncReplayPolicyUI();
});

el.replayModeMixed.addEventListener("click", () => {
  replayMixedMode = true;
  syncReplayPolicyUI();
});

el.inputReplayEvents.addEventListener("input", syncReplayPolicyUI);

document.querySelectorAll(".replay-preset-pill").forEach((pill) => {
  pill.addEventListener("click", () => {
    el.inputReplayEvents.value = pill.dataset.events;
    syncReplayPolicyUI();
  });
});

document.querySelectorAll(".cancel-preset-pill").forEach((pill) => {
  pill.addEventListener("click", () => {
    el.inputReplayCancel.value = pill.dataset.cancel;
    syncReplayPolicyUI();
  });
});

function setWriteControlsDisabled(disabled) {
  el.btnSubmit.disabled = disabled;
  el.btnSeed.disabled = disabled;
  el.btnClear.disabled = disabled;
  document.querySelectorAll(".cancel-btn").forEach((b) => {
    b.disabled = disabled;
  });
}

async function runWriteAction(fn) {
  if (writeBusy) return;
  writeBusy = true;
  setWriteControlsDisabled(true);
  try {
    await fn();
  } finally {
    setTimeout(() => {
      writeBusy = false;
      setWriteControlsDisabled(false);
    }, 300);
  }
}

function syncReplayButtonState() {
  const L = t();
  if (replayInFlight) {
    el.btnRunReplay.disabled = true;
    el.btnRunReplay.textContent = L.replayRunningBtn;
    return;
  }
  const remMs = replayCooldownUntil - Date.now();
  if (remMs > 0) {
    el.btnRunReplay.disabled = true;
    el.btnRunReplay.textContent = L.replayCooldownBtn((remMs / 1000).toFixed(1));
  } else {
    el.btnRunReplay.disabled = false;
    el.btnRunReplay.textContent = L.btnRunReplay;
  }
}

function startReplayCooldown(ms = 1600) {
  replayCooldownUntil = Date.now() + ms;
  if (replayCooldownTimer) clearInterval(replayCooldownTimer);
  syncReplayButtonState();
  replayCooldownTimer = setInterval(() => {
    if (Date.now() >= replayCooldownUntil) {
      clearInterval(replayCooldownTimer);
      replayCooldownTimer = null;
      replayCooldownUntil = 0;
    }
    syncReplayButtonState();
  }, 100);
}

el.orderForm.addEventListener("submit", (e) => {
  e.preventDefault();
  if (writeBusy) return;
  const price = parseInt(el.inputPrice.value, 10);
  const qty = parseInt(el.inputQty.value, 10);
  if (!price || !qty || price <= 0 || qty <= 0) return;

  runWriteAction(async () => {
    try {
      const res = await api("/api/order", "POST", {
        is_buy: currentSideIsBuy,
        price,
        qty,
      });
      renderSnapshot(res.snapshot);
      showToast(
        res.trades_count > 0
          ? t().toastOrderFilled(res.order_id, res.trades_count, fmtNs(res.elapsed_ns))
          : t().toastOrderResting(res.order_id, fmtNs(res.elapsed_ns))
      );
    } catch (err) {
      showToast(t().toastOrderFail(err.message));
    }
  });
});

el.btnRunReplay.addEventListener("click", async () => {
  if (replayInFlight || Date.now() < replayCooldownUntil) return;
  const events = parseInt(el.inputReplayEvents.value, 10) || 50000;
  const cancelPct = replayMixedMode
    ? Math.max(1, parseInt(el.inputReplayCancel.value, 10) || 5)
    : 0;
  replayInFlight = true;
  syncReplayButtonState();
  showToast(t().toastReplayRunning(fmtNum(events)));
  try {
    const snap = await api("/api/replay", "POST", {
      events,
      cancel_pct: cancelPct,
    });
    renderSnapshot(snap);
    showToast(
      t().toastReplayDone(
        Boolean(snap.replay?.clamped),
        fmtNum(Math.round(snap.replay.throughput_ops))
      )
    );
  } catch (err) {
    showToast(
      err.code === "REPLAY_COOLDOWN"
        ? t().toastReplayCooldown
        : t().toastReplayFail(err.message)
    );
  } finally {
    replayInFlight = false;
    startReplayCooldown(serverMode === "prod" ? 1600 : 300);
  }
});

el.btnSeed.addEventListener("click", () => {
  runWriteAction(async () => {
    try {
      const snap = await api("/api/reset", "POST", { seed_book: true });
      renderSnapshot(snap);
      showToast(t().toastSeedDone);
    } catch (err) {
      showToast(t().toastSeedFail(err.message));
    }
  });
});

el.btnClear.addEventListener("click", () => {
  runWriteAction(async () => {
    try {
      const snap = await api("/api/reset", "POST", { seed_book: false });
      renderSnapshot(snap);
      showToast(t().toastClearDone);
    } catch (err) {
      showToast(t().toastClearFail(err.message));
    }
  });
});

el.btnLimits.addEventListener("click", openLimitsModal);
el.btnOpenLimitsLink.addEventListener("click", openLimitsModal);
el.btnCloseModal.addEventListener("click", closeLimitsModal);
el.btnConfirmModal.addEventListener("click", closeLimitsModal);
el.limitsModal.addEventListener("click", (e) => {
  if (e.target === el.limitsModal) closeLimitsModal();
});
document.addEventListener("keydown", (e) => {
  if (e.key === "Escape" && !el.limitsModal.classList.contains("hidden")) {
    closeLimitsModal();
  }
});

// Initial load
applyStaticTranslations();
updateNotionalPreview();
if (!sessionStorage.getItem(NOTICE_SEEN_KEY)) {
  openLimitsModal();
}
api("/api/snapshot")
  .then(renderSnapshot)
  .catch((err) => showToast(t().toastConnectFail(err.message)));
