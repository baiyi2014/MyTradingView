# Qt TradingView（工作名：TV-Qt）

个人版 TradingView：基于 **Qt 6 / QML + C++** 的桌面行情分析终端。参考 <https://tv-tradingview.net/> 的产品形态，覆盖「图表分析 + 自选 + 价格/条件提醒」核心闭环，数据源可插拔（内置 Binance 公开接口，支持本地文件回放）。

- 单机运行、免登录、无云端依赖
- 原生 Qt 技术栈，不引入 WebView / 外部图表库
- 所有功能以「可持久化的本地工作区」为中心组织

---

## 1. 目标与非目标

### 目标

| 目标 | 说明 |
| --- | --- |
| 专业行情图表 | 多周期、多指标、多 pane、绘图工具、十字光标与联动 |
| 实时行情 | WebSocket 实时推送 + 历史K线增量补齐 + 本地缓存 |
| 自选与提醒 | 观察列表、价格/条件提醒、系统托盘通知 |
| 可插拔数据源 | 统一 `IDataSource` 抽象，内置 Binance 与本地文件回放 |
| 桌面级工作区 | 多图布局、布局模板、状态持久化、多显示器友好 |

### 非目标（V1 明确不做）

- 真实交易下单、账户资金、交易所私有接口
- 社区、社交、云同步、多端协同
- Pine Script 兼容解释器
- 市场筛选器（Screener）、Bar Replay（列入 V2）
- 移动端适配

---

## 2. 功能架构总览

```text
┌──────────────────────────────────────────────────────────────────────────┐
│ UI 层（QML）                                                              │
│  MainWindow ── 顶部工具栏 ── 图表网格 ── 右侧面板（自选/提醒/指标）        │
│       ├─ 图表视图（ChartView + 十字光标覆盖层 + 数据窗）                   │
│       ├─ 自选面板（WatchlistPanel）                                       │
│       └─ 提醒面板（AlertPanel）                                           │
├──────────────────────────────────────────────────────────────────────────┤
│ 应用服务层（C++ Services）                                                │
│  WorkspaceController  ChartController  AlertEngine  SettingsManager       │
│  LanguageManager（运行时语言切换）                                        │
├──────────────────────────────────────────────────────────────────────────┤
│ 核心域层（C++ Core）                                                      │
│  SeriesStore  PeriodAggregator  IndicatorEngine  DrawingStore             │
├──────────────────────────────────────────────────────────────────────────┤
│ 图表引擎（C++ + QML Overlay）                                             │
│  ChartItem(QSG)  Axes  Pane  HitTest  Viewport                             │
├──────────────────────────────────────────────────────────────────────────┤
│ 数据层（C++ Adapters）                                                    │
│  MarketDataHub → IDataSource（BinanceAdapter / FileReplayAdapter）        │
│  SqliteCache  QNetworkAccessManager  QWebSocket                           │
├──────────────────────────────────────────────────────────────────────────┤
│ 系统层：QSettings / 本地 JSON / QSystemTrayIcon / 系统通知                 │
└──────────────────────────────────────────────────────────────────────────┘
```

### 功能模块清单

| # | 模块 | 能力 | V1 |
| --- | --- | --- | --- |
| 1 | 图表工作区 | 单图/2图/4图/6图布局、每图独立标的与周期（工具栏作用于当前激活图）、图表间时间/十字光标联动、布局模板保存 | ✅ |
| 2 | 图表引擎 | 蜡烛/空心蜡烛/Heikin-Ashi/线/面积；1m~1M 周期（含周线/月线）；价格轴线性/对数/百分比；自动缩放、平移、复位 | ✅ |
| 3 | 指标系统 | 主图叠加（MA/EMA/BOLL）、副图 pane（VOL/MACD/RSI/KDJ）、参数编辑、增量计算 | ✅ |
| 4 | 绘图工具 | 趋势线、水平线、垂直线、矩形、平行通道、斐波那契回撤、文本、测量、箭头 | ✅ |
| 5 | 自选列表 | 分组、搜索、排序、涨跌幅、迷你走势、点击切换图表品种 | ✅ |
| 6 | 提醒 | 价格到达/突破/跌破、指标条件、K线收盘条件；托盘通知/声音；管理列表 | ✅ |
| 7 | 数据层 | 数据源抽象、WS 实时、历史 REST 补齐、周期聚合、SQLite 缓存、断线重连 | ✅ |
| 8 | 设置与持久化 | 主题、涨跌配色、时区、语言、布局、绘图、提醒、指标模板 | ✅ |
| 9 | 国际化 | 简体中文 / English 运行时切换、跟随系统语言、locale 数字与时间格式 | ✅ |
| 10 | 市场筛选器 | 多条件组合筛选、结果转自选 | V2 |
| 11 | Bar Replay | 历史数据逐 bar 回放、倍速播放 | V2 |
| 12 | 更多数据源 | 股票/期货/指数适配器 | V2 |

---

## 3. 界面布局

```text
┌──────────────────────────────────────────────────────────────────────────┐
│ 品种搜索 │ 周期 1m 5m 15m 1h 4h 1D 1W 1M │ 图表类型 │ 指标 │ 布局 │ 设置      │
├────┬─────────────────────────────────────────────────────┬───────────────┤
│ 绘 │                                                     │  [自选][提醒] │
│ 图 │                  Chart Pane 1                       │  ─────────── │
│ 工 │        （K线 + 指标 + 绘图 + 十字光标）              │  BTCUSDT   ▲2.1%│
│ 具 │                                                     │  ETHUSDT   ▼0.8%│
│ 栏 ├─────────────────────────────────────────────────────┤  SOLUSDT   ▲5.3%│
│    │                  Chart Pane 2                       │  ┄┄┄┄┄┄┄┄┄┄ │
│    │        （副图：MACD / RSI / VOL）                    │  + 添加分组   │
├────┴─────────────────────────────────────────────────────┴───────────────┤
│ 状态栏：连接状态 │ K线数量 │ 延迟 │ 十字光标 OHLC │ 最后更新              │
└──────────────────────────────────────────────────────────────────────────┘
```

- 左侧：绘图工具栏（垂直图标条）
- 右侧：可折叠面板（自选 / 提醒 / 指标 / 设置）
- 图表底部 / 右侧：时间轴 / 价格轴，支持拖动轴缩放
- 多图布局时每个 pane 独立工具条，联动开关位于顶部工具栏

---

## 4. 分层设计与数据流

### 4.1 数据流

```text
WebSocket/REST ──► IDataSource ──► MarketDataHub ──► SeriesStore（内存K线序列）
                                                     │
                        ┌────────────────────────────┼────────────────────────┐
                        ▼                            ▼                        ▼
              PeriodAggregator              IndicatorEngine            AlertEngine
              （周期切换/聚合）             （增量指标计算）           （条件判断/触发）
                        │                            │                        │
                        └────────────► ChartItem 渲染 ◄┘                        ▼
                                        │                            系统通知/托盘/声音
                                        ▼
                              QML Overlay（十字光标/数据窗/绘图交互）
```

### 4.2 关键设计原则

1. **单向数据流**：数据源只通过 `MarketDataHub` 写入序列，UI 只读取与订阅信号，不直接访问网络。
2. **增量优先**：新K线到达时只更新尾部；历史补齐、周期切换、参数变更时才全量重算。
3. **渲染与交互分离**：C++ `QQuickItem` 用 SceneGraph 批量绘制K线与指标；十字光标、标签、对话框用 QML 覆盖层实现，降低绘制复杂度。
4. **状态集中管理**：布局、自选、绘图、提醒全部经 `WorkspaceController` + `SettingsManager` 持久化，崩溃后可恢复。

---

## 5. 核心接口与数据结构

### 5.1 行情数据

```cpp
struct Candle {
    qint64  openTime;   // ms, UTC
    qint64  closeTime;  // ms
    double  open, high, low, close, volume;
    bool    closed;     // 是否为已收盘K线
};

struct SeriesKey {          // 唯一标识一条K线序列
    QString sourceId;       // "binance" / "file"
    QString symbol;         // "BTCUSDT"
    QString interval;       // "1m" / "1h" / "1d" ...
};

class IDataSource : public QObject {
    Q_OBJECT
public:
    virtual QString id() const = 0;
    virtual QVector<SymbolInfo> symbols() const = 0;
    virtual void fetchCandles(const SeriesKey& key, qint64 from, qint64 to,
                              int limit, Callback cb) = 0;
    virtual void subscribe(const SeriesKey& key) = 0;
    virtual void unsubscribe(const SeriesKey& key) = 0;

signals:
    void candleUpdated(const SeriesKey& key, const Candle& candle);
    void connectionStateChanged(bool online);
};
```

- `MarketDataHub`：负责订阅引用计数、缓存命中、历史缺口补齐、重连与重订阅。
- 断线自愈：WebSocket 断开后按 3s→15s 指数退避重连；重连成功时对每个活跃序列以本地最后一根 K 线开盘时间为 `startTime` 走 REST 补拉缺失区间，与已有序列按 `openTime` 去重合并（同一根则用最新值覆盖），单次 1000 根为上限、缺口更长时分批续拉；断线期间历史从未成功的序列会重新拉取首屏数据。
- 周期聚合：以数据源最小周期（如 1m）为基准，本地聚合出 5m/15m/1h/4h/1d；数据源直接支持的长周期优先直接请求。
- 缓存：SQLite 表 `candles(source, symbol, interval, open_time, o,h,l,c,v)`，启动时先读缓存再增量拉取。

### 5.2 指标

```cpp
struct IndicatorSpec {
    QString id;             // "ma" / "macd" / "rsi" ...
    QVariantMap params;     // {"length": 20, "source": "close"}
    QVariantMap styles;     // 线宽、颜色、可见性
    bool overlay;           // true=主图叠加, false=独立副图
};

struct IndicatorOutput {
    QString name;           // "MA20" / "MACD" / "Signal"
    QVector<double> values; // 与Candle等长，NaN表示无效
    QVector<double> histogram; // 柱状输出（MACD用）
};
```

指标注册表 `IndicatorRegistry` 按 id 创建实例；每个指标实现 `calc(const Series&, params) -> QVector<IndicatorOutput>`，并支持 `appendLast()` 增量更新。

### 5.3 绘图对象

```json
{
  "id": "uuid",
  "tool": "trendline",
  "series": {"sourceId": "binance", "symbol": "BTCUSDT", "interval": "1h"},
  "anchors": [{"time": 1730000000000, "price": 91200.5}, {"time": 1730500000000, "price": 94800}],
  "style": {"color": "#2962FF", "width": 2, "dashed": false},
  "visible": true
}
```

- 锚点使用「时间 + 价格」逻辑坐标，缩放/平移时自动映射屏幕坐标。
- 支持 OHLC 吸附开关、选中高亮、拖拽移动、Delete 删除、`Ctrl+Z/Y` 撤销重做。

### 5.4 提醒规则

```json
{
  "id": "uuid",
  "type": "price_cross",        // price_cross | price_reach | indicator_cross | candle_close
  "series": {"sourceId": "binance", "symbol": "BTCUSDT", "interval": "1h"},
  "params": {"value": 95000, "direction": "above"},
  "actions": ["tray", "sound", "log"],
  "repeat": false,
  "enabled": true,
  "lastTriggered": 0
}
```

触发条件在**已收盘K线**或实时价格上判断，避免未收盘K线导致重复触发。

---

## 6. 图表引擎设计

### 6.1 渲染

- `ChartItem : QQuickItem`，重写 `updatePaintNode()`，使用 `QSGGeometryNode` 批量提交蜡烛柱、影线、折线、面积带。
- 视口模型：`{startIndex, endIndex, priceMin, priceMax, priceScale, barSpacing}`，浮点索引支持平滑缩放。
- 数据量保护：可见区外不做几何构建；超过 2000 根可见K线时切换为线图式抽样/聚合渲染。
- 轴与文字：价格轴/时间轴刻度由 C++ 计算后输出为 `QStringList` 属性，QML 绘制文字；或使用 `QSGTextNode`（实现时二选一，优先 QML 文字层）。

### 6.2 交互

| 操作 | 行为 |
| --- | --- |
| 滚轮 | 以光标位置为中心缩放 |
| 拖拽图表区 | 平移时间/价格 |
| 拖拽价格轴 | 纵向缩放 |
| 拖拽时间轴 | 横向缩放 |
| 双击 | 自动适配可见数据 |
| 十字光标 | 吸附最近K线，显示 OHLC/指标值 |
| 键盘 ← → + - | 平移 / 缩放 |

### 6.3 Pane 管理

- 图表 = 1 个主 pane + N 个副 pane（可增删、拖动分隔条调整高度）。
- 每个 pane 独立价格轴；副 pane 高度持久化。
- 指标面板可拖拽到主图/副图，支持显示隐藏与参数编辑。

---

## 7. 提醒引擎

```text
AlertEngine
 ├─ 订阅 MarketDataHub 的 candleUpdated / priceTick
 ├─ 规则索引：按 SeriesKey 分组，避免每条规则全量遍历
 ├─ 判定：价格类（实时价）+ 指标类（K线收盘后）
 ├─ 触发：去抖（同向仅触发一次）→ 记录 lastTriggered → 派发动作
 └─ 动作：托盘气泡 / 系统通知 / 提示音 / 图表闪烁 / 日志
```

- 应用最小化到托盘后继续运行（`QSystemTrayIcon` + 关闭窗口拦截）。
- 提醒列表支持启用/禁用、编辑、删除、清空已触发。
- 重启后恢复规则；`repeat=false` 的规则触发后自动禁用。

---

## 8. 目录结构（规划）

```text
TradingView/
├─ CMakeLists.txt
├─ README.md
├─ docs/                       # 详细设计文档（后续按需补充）
├─ i18n/                       # 翻译源文件：app_en_US.ts（源语言为中文）
├─ src/
│  ├─ main.cpp
│  ├─ core/                    # Candle、SeriesKey、Series、PeriodAggregator
│  ├─ indicators/              # IndicatorRegistry 与内置指标
│  ├─ drawing/                 # 绘图对象模型、命中测试、序列化
│  ├─ data/
│  │  ├─ IDataSource.h
│  │  ├─ MarketDataHub.{h,cpp}
│  │  ├─ binance/              # REST + WebSocket 适配器
│  │  └─ file/                 # CSV/JSON 回放适配器
│  ├─ chart/                   # ChartItem、Axes、Pane、Viewport
│  ├─ services/                # WorkspaceController、ChartController、AlertEngine、LanguageManager
│  ├─ models/                  # SymbolListModel、AlertListModel、DrawingListModel
│  ├─ storage/                 # SettingsManager、SqliteCache
│  └─ app/                     # AppContext、全局单例装配
├─ qml/
│  ├─ Main.qml
│  ├─ theme/                   # 深色/浅色主题、配色、字体
│  ├─ components/              # 通用控件（按钮、弹窗、搜索框）
│  ├─ chart/                   # ChartView、Crosshair、PriceAxis、TimeAxis
│  └─ panels/                  # Watchlist、Alerts、Indicators、Settings
└─ resources/                  # 图标、字体、示例数据、编译后的 .qm
```

---

## 9. 国际化（中英文切换）

### 9.1 范围

- 支持语言：`简体中文（zh_CN）`、`English（en_US）`，默认「跟随系统」，也可手动指定。
- 切换即时生效、无需重启；语言偏好写入 QSettings，重启后保持。
- 不翻译：品种代码（BTCUSDT）、指标缩写（MA/MACD/RSI/BOLL）、数据源与交易所名称。

### 9.2 实现方案

| 环节 | 方案 |
| --- | --- |
| 文案提取 | C++ 用 `tr()`、QML 用 `qsTr()`；`lupdate` 生成 `i18n/app_zh_CN.ts`、`i18n/app_en_US.ts` |
| 编译打包 | CMake `qt_add_translations` / `lrelease` 产出 `.qm`，编入 Qt 资源 |
| 切换 | `LanguageManager::setLanguage()`：先卸载旧 `QTranslator`，再安装新表 |
| QML 刷新 | `LanguageManager` 暴露 `language` 属性，根组件监听 `retranslate` 信号，`qsTr()` 绑定自动重算 |
| 持久化 | QSettings `ui/language`，取值 `system` / `zh_CN` / `en_US` |

### 9.3 文案与格式规范

- 所有用户可见文案（按钮、提示、托盘气泡、提醒消息、错误信息）必须走翻译函数，禁止硬编码。
- 带参数文案使用占位符 `qsTr("已添加 %1 到自选").arg(symbol)`，整句作为可翻译单元。
- 数字、涨跌幅、成交量按当前 locale 分组与小数位格式化；时间戳按设置时区换算显示。
- 英文文案通常更长：按钮与标签使用自适应宽度或 `elide`，避免切换后截断/溢出。
- 提醒通知、状态栏等动态文案在触发时按当前语言生成，不做预缓存。
- 未翻译词条以源语言兜底，界面不得出现翻译 key。

### 9.4 设置入口

设置面板 → 「界面 / Language」提供 `跟随系统`、`简体中文`、`English` 三项，切换后立即刷新主窗口、面板与所有已打开图表。

---

## 10. 技术栈与关键技术决策

| 项 | 选择 | 理由 |
| --- | --- | --- |
| 框架 | Qt 6.5+（Quick、QuickControls2、Network、WebSockets、Sql） | 原生、单进程、跨平台 |
| 语言 | C++20（核心）+ QML（界面） | 计算与渲染性能，界面迭代快 |
| 构建 | CMake + qt_add_qml_module | Qt6 官方推荐 |
| 图表渲染 | 自定义 `QQuickItem` + SceneGraph | 大批量K线性能优于 Canvas |
| 网络 | QNetworkAccessManager + QWebSocket | 与 Qt 事件循环一致 |
| 持久化 | SQLite（K线缓存）+ JSON（布局/绘图/提醒）+ QSettings | 分工清晰、易调试 |
| 通知 | QSystemTrayIcon + 自绘 Toast | 不依赖平台额外组件 |
| 国际化 | Qt Linguist（lupdate / lrelease）+ QTranslator | 标准工具链，运行期热切换 |
| 图表数据模型 | 内存 ring buffer + 变更信号 | 避免 QAbstractListModel 百万行开销 |

---

## 11. 里程碑（V1：看盘 + 提醒）

| 阶段 | 内容 | 交付标准 | 状态 |
| --- | --- | --- | --- |
| M0 | 工程骨架：CMake、主窗口、主题、布局框架、i18n 骨架 | 可启动，空工作区布局正确，中英文可切换 | ✅ 已完成 |
| M1 | 静态K线渲染：ChartItem（SceneGraph）、坐标轴、视口、十字光标 | 内置示例数据可缩放/平移/读数 | ✅ 已完成 |
| M2 | 数据接入：IDataSource、Binance REST+WS、MarketDataHub | 实时K线刷新，周期切换正常 | ✅ 已完成 |
| M3 | 指标系统：MA/EMA/BOLL 主图，VOL/MACD/RSI/KDJ 副图与参数面板 | 指标数值与公式一致，主副图时间轴对齐 | ✅ 已完成 |
| M4 | 绘图工具：趋势线、水平线、矩形、斐波那契；选中拖动与删除 | 绘图可保存并随缩放/平移正确跟随 | ✅ 已完成 |
| M5 | 多图布局与联动：1/2/4 图、共享视口、跨图十字光标、联动开关 | 多图同步缩放平移，光标与图例联动 | ✅ 已完成 |
| M6 | 自选列表：miniTicker 实时价、增删排序、选中切换品种 | 价格/涨跌幅实时刷新，重启后保留自选 | ✅ 已完成 |
| M7 | 提醒：价格上穿/下穿规则、应用内通知、启停与持久化 | 触发准确、不重复触发，重启后规则保留 | ✅ 已完成 |
| M8 | 设置持久化：主题、指标配置、布局与当前品种/周期 | 重启后界面恢复上次状态 | ✅ 已完成 |

尚未实现（V1 后续可补充）：托盘通知与最小化后台提醒、9 类绘图工具（垂直线/通道/文本/测量）与撤销重做、SQLite 历史缓存、快捷键与布局模板。

V2 候选：市场筛选器、Bar Replay、更多数据源（股票/期货）、指标公式自定义。

---

## 12. 验收与性能目标

| 指标 | 目标 | 当前状态 |
| --- | --- | --- |
| 平移/缩放帧率 | 100k 根内存K线下 ≥ 55 FPS（1080p，中端独显/核显） | ✅ 实测：100,000 根、MA20/EMA50+MACD、每 16ms 平移一次，稳定 60–66 FPS（VSync 60Hz 封顶） |
| 启动时间 | 冷启动 < 2s，缓存命中后首屏K线 < 500ms | ⚠️ Release 实测（自 `main()` 起）：首帧约 2.5s、首 K 线约 2.5–3.0s，未达 <2s；测试机 QML 磁盘缓存目录不可写，每次启动重新编译 QML，缓存可用时应更快。无本地历史缓存，600 根 REST 数据在 UI 就绪后约 0.35–0.5s 到达 |
| 内存占用 | 常规使用 < 500MB | ✅ 实测 205.6 MB 工作集（100k 根 + 指标，1 图） |
| 实时延迟 | WebSocket 行情端到端 < 1s | ⚠️ 观测为秒级以内（miniTicker 约 1s 推送），未精确测量 |
| 断线恢复 | 网络恢复后 3s 内自动重连并补齐缺口 | ✅ 实测：模拟断开后 3.5s 重连，重连成功即刻按本地最后一根 K 线 `startTime` 补拉，缺失的 1 根 K 线正确并入（600→601）；重连采用 3s→15s 指数退避，单次补拉上限 1000 根，缺口更长时按批续拉 |
| 持久化 | 异常退出后布局/绘图/提醒不丢失 | ⚠️ 正常退出验证通过；设置、绘图、自选、提醒、布局均已落盘，异常退出未专项测试 |
| 语言切换 | 切换 ≤ 100ms 生效，无需重启，界面无文字截断或溢出 | ✅ 运行时即时切换，无需重启；未做逐屏溢出检查 |

> 实测环境：Windows 11 家庭中文版 · AMD Ryzen 7 5800H（8C/16T）· AMD Radeon 核显 · 16GB 内存（可用约 13.9GB）· Qt 6.7.3 / MSVC 2022 Release 构建 · 窗口 1440×900（屏幕 2560×1600）。
> 测试方法：启动计时从 `main()` 开始（不含进程加载），取首帧与首根 K 线到达时间，3 次运行取区间；帧率用 `QQuickWindow::frameSwapped` 每秒统计，连续平移 6 秒；内存取运行 5 秒时进程工作集。
> 注意：100k 根场景使用内置示例数据；测试机 QML 磁盘缓存不可写，启动耗时为偏悲观值，正常机器首次之后应明显更快。

---

## 13. 风险与应对

| 风险 | 应对 |
| --- | --- |
| 交易所接口限频 | 请求合并 + 指数退避 + 缓存优先 |
| 未收盘K线重复触发提醒 | 条件类提醒仅在 `closed=true` 时判定 |
| 超长序列渲染卡顿 | 可见区构建 + LOD 抽样 + 柱宽阈值切换线图 |
| QML/C++ 数据同步开销 | 只暴露必要属性与变更信号，批量更新合并到帧 |
| 单机无账户体系 | 配置全部本地化，提供导入/导出 JSON 备份 |

---

## 14. 构建、运行与打包

**环境要求**：Qt 6.5+（`msvc2022_64`）、Visual Studio 2022 C++ 工具链、CMake 3.21+。

**构建与运行**

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 `
      -DCMAKE_PREFIX_PATH="D:/Qt/6.7.3/6.7.3/msvc2022_64"
cmake --build build --config Release
```

运行前把 Qt 的 `bin` 目录加入 `PATH`（或直接运行打包产物）：

```powershell
$env:PATH = "D:/Qt/6.7.3/6.7.3/msvc2022_64/bin;$env:PATH"
.\build\Release\MyTradingView.exe
```

**打包（windeployqt）**

仓库提供 [scripts/package.ps1](scripts/package.ps1)，一条命令完成编译 + 依赖收集，产物在 `dist/MyTradingView`：

```powershell
.\scripts\package.ps1 -QtDir "D:/Qt/6.7.3/6.7.3/msvc2022_64"
```

脚本未显式指定 `-CMakeExe` 时使用 PATH 中的 `cmake`；Qt 路径也可用环境变量 `QT_DIR` 提供。等价手工步骤：

```powershell
windeployqt --release --no-translations --qmldir qml dist/MyTradingView/MyTradingView.exe
```

说明：QML 与翻译资源已编译进可执行文件，`--no-translations` 只是不额外拷贝 Qt 自带翻译；`--qmldir` 用于扫描 `QtQuick`/`QtQuick.Controls` 等模块依赖。把整个 `dist/MyTradingView` 目录拷到未安装 Qt 的 Windows 机器即可运行（需安装 VC++ 2015-2022 运行库）。程序设置保存在注册表 `HKCU\Software\MyTradingView`。

---

## 15. 开发约定

- 模块边界：`qml/` 不直接发网络请求，不直接读写文件，全部经 C++ 服务暴露。
- 命名：C++ `PascalCase` 类型 / `camelCase` 成员；QML 文件与组件 `PascalCase.qml`。
- 单位：所有时间戳统一 UTC 毫秒（`qint64`），显示层按设置时区换算。
- 配色：涨跌色、背景、网格集中在 `qml/theme/Theme.qml`，禁止散落硬编码。
- 国际化：用户可见文案一律 `qsTr()`/`tr()`，禁止硬编码中文；新增文案同步更新 `i18n/*.ts`；指标缩写与品种代码不翻译。
- 每完成一个里程碑补充对应 `docs/` 设计与接口说明。
