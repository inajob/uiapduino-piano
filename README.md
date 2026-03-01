# uiapduino-piano

[UIAPduino Pro Micro CH32V003 v1.4](https://www.uiap.jp/uiapduino/pro-micro/ch32v003/v1dot4) を使用した、最大3音の同時発音（和音）が可能な簡易電子ピアノプロジェクトです。

[![Demonstration Video](https://img.youtube.com/vi/O8TE0JtaixU/0.jpg)](https://www.youtube.com/shorts/O8TE0JtaixU)
*(クリックして演奏動画を再生)*

軽量開発フレームワーク [ch32fun](https://github.com/cnlohr/ch32fun) をベースに、PlatformIO でビルド・書き込みができるように構成されています。

## 特徴

- **3音ポリフォニック:** 3つの独立したオシレータを合成し、和音を演奏可能。
- **8-bit PWM オーディオ:** TIM1 CH3 (PC3) を使用した高速 PWM 出力。
- **UIAPduino 最適化:** Pro Micro 形状の UIAPduino に合わせたピンアサイン。
- **超軽量:** 数KBのバイナリで動作し、高速な応答性を実現。

## ハードウェア構成

### 使用ボード
- **UIAPduino CH32V003 Pro Micro v1.4**

### ピンアサイン

| ピアノ音階 | ポート名 | 備考 |
| :--- | :--- | :--- |
| **PWM 出力** | **PC3** | 圧電スピーカー等を接続 |
| ド (Do) | PC1 | 内部プルアップ使用 (Active Low) |
| レ (Re) | PC2 | 〃 |
| ミ (Mi) | PD0 | 〃 |
| ファ (Fa) | PC6 | 〃 |
| ソ (So) | PC7 | 〃 |
| ラ (La) | PC5 | 〃 |
| シ (Si) | PA2 | 〃 |
| 高いド | PA1 | 〃 |

## 開発環境のセットアップ

### 1. 準備
PlatformIO がインストールされた VSCode 環境を推奨します。

### 2. クローン (サブモジュールを含む)
```bash
git clone --recursive https://github.com/your-username/uiapduino-piano.git
cd uiapduino-piano
```

### 3. ビルドと書き込み
UIAPduino を PC に接続し（USB または WCH-LinkE 等のデバッガ）、以下のコマンドを実行します。

```bash
# ビルド
pio run -e piano

# 書き込み
# USB 経由で書き込む場合 (minichlink 等を利用)
pio run -e piano -t upload
```

※ UIAPduino は USB 経由での書き込みに対応しているため、デバッガ（WCH-LinkE）の使用はオプションです。詳細な書き込み方法については UIAPduino のマニュアルを参照してください。

## プロジェクト構造

- `ch32fun/`: [ch32fun](https://github.com/cnlohr/ch32fun) サブモジュール
- `projects/piano/`: ピアノ本体のソースコード
  - `piano.c`: メインロジック（PWM生成・入力スキャン）
  - `funconfig.h`: ch32fun の動作設定
- `platformio.ini`: PlatformIO プロジェクト構成
- `.github/`: ビルド自動化スクリプト（リンクスクリプト生成等）

