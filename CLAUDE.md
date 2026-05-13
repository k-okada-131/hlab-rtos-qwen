# CLAUDE.md

このファイルはSTM32を用いたカップラーメンタイマの作成に関する仕様書です．

## OS
- TOPPERS/ASPカーネルを使用する
  - ITRON仕様をベースにしているが異なるため，必ずコードの書く前にはマニュアルを読むこと
  - マニュアルにも間違いあるため，マニュアル通りに記載してもコンパイルエラーが出ることがある．その場合はエラーを報告すること

## 重要な前提（必読）

- ASPカーネルは **μITRON 4.0仕様をベースとしているが完全互換ではない**。`TA_TFIFO`/`TA_MFIFO` 等の値=0属性，`acre_*`/`del_*` の動的生成API，`frsm_tsk`/`set_tim` 等は **使えない**。差分の詳細は `doc/TOPPERS-ASP_RTOS仕様.md` の §1.1 を参照。
- **すべてのカーネルオブジェクトは静的API（`.cfg`）で生成**する。動的生成APIはASP標準では未サポート。タスク・セマフォ・イベントフラグ・データキュー・ミューテックス・固定長メモリプール・周期ハンドラ・アラームハンドラ・ISR等は `.cfg` の `CRE_*`/`DEF_*`/`ATT_*`/`CFG_INT` で予め登録する。

## マニュアル

`doc/` 配下のスタイルガイドを参照すること（`skill/references/` にも英名で同内容のコピーあり）。

- `doc/TOPPERS-ASP_RTOS仕様.md` — 概念・状態モデル・初期化／終了。**§1.1 にμITRON 4.0との差分一覧**
- `doc/TOPPERS-ASP_API仕様.md` — サービスコール（C言語API）
- `doc/TOPPERS-ASP_静的API_API仕様.md` — `.cfg` の静的API
- `doc/TOPPERS-ASP_静的API_エラー.md` — エラーコード一覧
- `doc/TOPPERS-ASP_クイックルール.md` — FreeRTOS/Zephyr対応表＋頻出パターン

## サンプル

`example/` 配下のサンプル19本をテンプレートとして使う。インデックスは `example/README.md` を参照。

## 概要
- タイマを起動してから，設定した時間が経過したことを知らせる．
- 設定時間は30秒刻みで設定できる．

## 実装ステータス
- [x] ハードウェア抽象化レイヤ（`device/`）: 実装済み
- [ ] アプリケーションロジック（`cup_timer/`）: 未実装（設計段階）

## 実装詳細

### 1. タスクおよびハンドラの優先度
- **周期ハンドラ**: 高優先度（カーネル規定の優先度）
- **タイマタスク**: 優先度 10
- **LED4点滅タスク**: 優先度 11

### 2. イベントフラグの定義
- `FLG_TIMER` および `FLG_BLINK` の各ビット定義は、`cup_timer.h` 内に `#define` マクロとして定義する。

### 3. スイッチの論理レベル
- 本プロジェクトでは、「High (1) = ON」として扱う。

### 4. LED1の点滅制御
- `LED1_BLINK_HANDLER` 内で LED1 の状態を反転（トグル）させることで、タスクを介さず独立して点滅させる。

### 5. 初期化シーケンス
1. **ハードウェア初期化**: `led_init`, `switch_slide_init`, `switch_push_init` 等の関数を順次呼び出し、物理ポートを初期化する。
2. **カーネルオブジェクト生成**: ASPカーネルの起動処理により、`.cfg` ファイルの定義に基づきタスクやイベントフラグが自動的に生成される。

## スイッチとLEDの使い方
- LED1：電源がONであること（プログラムが動いていること）を表示
- LED2：PUSH1が押されたことを表示
- LED4：タイマが動いていることを表示
- SW1：タイマを起動・停止
- PUSH1：設定時間を30秒延長

## 外部仕様
- 電源がONの間（プログラムが動いている間），LED1の点灯・消灯を1秒間隔で繰り返す．
- SW1がONになると設定時間を30秒にして，タイマを起動する．
- SW1がOFFになると，タイマを停止する．
- タイマが動いている間にPUSH1がONになると，ONの間LED2を点灯させ，設定時間を30秒延長する．
- タイマが動いている間は，10秒間隔で，LED4を2回点滅させる．LED4の2回点滅は，点灯・消灯を0.25秒間隔で2回繰り返すことで行う．
- 設定時間が経過すると，LED4を15秒間点滅させた後，消灯する．LED4の点滅は，点灯・消灯を0.25秒間隔で繰り返すことで行う．

## ビルド
- ビルドはCygwin環境で行う
  - c:\cygwin64\bin\bash.exe を使用する
- ビルドコマンドは以下の通り
```
cd cup_timer
make
```

## 実行環境
- NUCLEO-F401RE
  - ST-Linkによるデバッグが可能  

## 設計
### 設計方針
- タスク
    - タイマーを管理するタイマータスクと，LED4の点滅を行うLED4点滅タスクの2つ
- 周期ハンドラ
    - スイッチの状態取得は周期ハンドラで行う
    - 各種時間制性も周期ハンドラで行う
- イベント通知
    - 周期ハンドラとタスク間，タスク間のイベント通知はイベントフラグにより行う

## タイマタスクの設計
- イベント（`FLG_TIMER`）
    - `TIMER_SW1_ON` (0x01)：SW1 ON
    - `TIMER_SW1_OFF` (0x02)：SW1 OFF
    - `TIMER_PUSH1_ON` (0x04)：PUSH1 ON
    - `TIMER_BASE_TIME` (0x08)：１秒経過
- 状態遷移図
@startuml
[*] --> タイマーOFF

タイマーOFF : entry / 
タイマーOFF --> タイマーOFF : SW1 OFF / LED1 OFF
タイマーOFF --> タイマーON : SW1 ON / timeout = 30

タイマーON --> タイマーON : SW8 ON / timeout += 30
タイマーON --> タイマーOFF : SW1 OFF / LED4 OFF
タイマーON --> C : 1秒経過 / timeout -= 1

state C <<choice>>
C --> タイマーOFF : if (timeout == 0) /\nLED4点滅タスクに60回点滅要求
C --> タイマーON : [else] /\nif ((timeout %% 10) == 0)\nLED4点滅タスクに4回点滅要求

@enduml


## LED4点滅タスク
- イベント（`FLG_BLINK`）
    - `BLINK_ACTIVE` (0x01)：アクティブ点滅要求（2回点滅）
    - `BLINK_TIMEOUT` (0x02)：タイムアウト通知（15秒間点滅）
    - `BLINK_OFF` (0x08)：OFF通知
    - `BLINK_BLINK` (0x04)：0.25秒経過（点滅タイミング）
- 状態遷移図
@startuml
[*] --> 休止

state 点滅 {
  [*] --> 点灯
  点灯 --> 消灯 : 0.25秒経過 /\nbcount -= 1\nLED4消灯
  消灯 --> 点灯 : 0.25秒経過 /\nbcount -= 1\nLED4点灯
}

休止 --> 点滅 : タイムアウト通知 /\nbcount = 60
休止 --> 点滅 : 4回点滅要求 /\nbcount = 4
点滅 --> 休止 : OFF通知 /\nLED4消灯

@enduml

### 周期ハンドラと初期化ルーチン
- 周期ハンドラ
    - `LED1_BLINK_HANDLER` (led1_blink_handler) ：1秒周期
    - `LED4_BLINK_TIME_HANDLER` (led4_blink_time_handler) ：250ms周期
    - `SW_SCAN_HANDLER` (sw_scan_handler) ：10ms周期
    - `BASE_TIME_HANDLER` (base_time_handler) ：1秒周期

### 初期化ルーチン
- ハードウェアを初期化
- スイッチの初期状態を初期化

## 時間定数の計算根拠
- LED4点滅周期：`LED4_BLINK_INTERVAL` = 250ms
- 2回点滅（アクティブ時）：`ACT_BLINK_TIME` (4回状態遷移) $\times$ 250ms = 1.0秒
- 15秒点滅（タイムアウト時）：`TIMEOUT_BLINK` (60回状態遷移) $\times$ 250ms = 15.0秒

## アーキテクチャ

### ディレクトリ構成
- [cup_timer/](cup_timer/) — アプリケーションプロジェクト
- [device/](device/) — STM32F4共通ハードウェアライブラリ

### 主要ファイル
| ファイル | 役割 |
|----------|------|
| [cup_timer/cup_timer.c](cup_timer/cup_timer.c) | タスクなど |
| [cup_timer/cup_timer.h](cup_timer/cup_timer.h) | cup_timerのタスク定義など |
| [cup_timer/asp_prog.cfg](cup_timer/asp_prog.cfg) | カーネルコンフィギュレーションファイル |
| [cup_timer/Makefile](cup_timer/Makefile) | メイクファイル |

### 共通ファイル
| ファイル | 役割 |
|----------|------|
| [device/device.c](device/device.c) | デバイスドライバ |
| [device/device.h](device/device.h) | 上記のヘッダファイル |
| [device/cmsis_f4.h](device/cmsis_f4.h) | Cortex-M4用定義 |
| [device/stm32f4xx.h](device/stm32f4xx.h) | ハードウェア初期化等の必要定義 |

## 開発規則
- 命名規則はsnake_caseを用いること
- 既存のコードの修正は行わず，追記によってコードを記述すること
- カーネルAPIの呼び出しなどのエラーハンドリングは `SVC_PERROR` を用いて `syslog` に出力すること（出力先はCOMポート）
- ビルドはcygwin環境で以下のコマンドで実施
```
cd cup_timer
make
```
