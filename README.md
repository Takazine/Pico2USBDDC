# Pico2USBDDC (USB Digital Audio Device) NOS mode

本プロジェクトは、虹色アリスさんのPico2UltraHiResUSBDDCをベースにRP2350(RaspberryPiPico2)上で動作する、**USB Audio Class 1.0** に準拠した **USBデジタルオーディオコンバータ（USB-DDC）** です。 
MCKL出力を追加して対応DACの拡大をはかりました。
本ブランチは強制NOSモード動作です。　アップサンプリング時にフィルタを通さず前値ホールドで352.8kHz/384kHzのI2Sを出力し、DAC-IC内部のSRCを実質的に無効化します。　ICの種類によってはさらに2倍のfsが必要かもしれません。

---

## 🔍 概要

本デバイスは、PCなどのUSBホストからオーディオ信号を受け取り、**リアルタイムで最大32倍のアップサンプリング**を行い、DACチップへ32bit I²S形式で出力するUSB-DDC（Digital to Digital Converter）です。  
信号処理には Raspberry Pi Pico2（RP2350）を採用し、**マルチコア構成・DMA・PIO** を駆使して低遅延・高精度なオーディオ信号伝送を実現しています。

---

## ✨ 特長

- USB Audio Class 1.0 準拠（OS標準ドライバで動作）
- リアルタイム・FIR/IIRハイブリッドフィルタによる最大32倍アップサンプリング(16倍以下ではすべてFIRで変換します)
- 2ch ステレオ PCM 入力（16bit / 24bit）
- 複数のDACチップと動作確認済（TI PCM5102, ESS ES9038Q2M等）
- MCLK出力（Combo384ライク動作：44.1/48kHz時512fs、88.2/96KHz時256fs）
- MUTE出力（Combo384ライク動作：LでMUTE解除）

---

## 🔈 入力仕様（USB側）

| パラメータ       | 値                                |
| ---------------- | --------------------------------- |
| オーディオクラス | USB Audio Class 1.0               |
| チャンネル数     | 2ch ステレオ                      |
| ビット深度       | 16bit / 24bit (整数型)            |
| サンプルレート   | 44.1kHz / 48kHz / 88.2kHz / 96kHz |

- ***入力サンプリング周波数に応じてカラーLED表示します***
  - 44.1kHz：赤
  - 48kHz　：緑
  - 88.2kHz：紫
  - 96kHz　：水色

  <img src="image/neopix_color.jpg" alt="neopix led" width="50%"> \
    24bit入力時は、USB-Cの反対側の黄LEDも追加点灯します


---

## 🔊 出力仕様（I²S側）

| パラメータ     | 値                                                                              |
| -------------- | ------------------------------------------------------------------------------- |
| フォーマット   | I²S 32bit（左右チャンネル交互）                                                 |
| チャンネル数   | 2ch ステレオ                                                                    |
| ビット深度     | 固定 32bit（int）                                                               |
| サンプルレート | 最大 1536kHz / 1411.2kHz（入力に応じて自動切替）                                |
| 対応出力周波数 | 1536kHz / 1411.2kHz , 768kHz / 705.6kHz , 384kHz / 352.8kHz , 192kHz / 176.4kHz |

---
## ✨ SYSCLOCK最適化設定

| 系列 | `sysclock`<br> (PLL設定 / `REFDIV=1`) | 出力FS | 再生周波数誤差 | PIO 分周比 | 分数分周ジッター |
| --- | :---: | :---: | :---: | :---: | :---: |
| core0 8x NOS<br>44.1k / 88.2k | `135.428571 MHz`<br>(`948M / (7×1)`) | 352,800 Hz | `-344.19 ppm`<br>(`-0.60 cent`) | `3 + 0/256`<br>(`BCK = sys/6`) | `0.00 ns` |
| core0 8x NOS<br>48k / 96k | `147.428571 MHz`<br>(`1032M / (7×1)`) | 384,000 Hz | `-186.01 ppm`<br>(`-0.32 cent`) | `3 + 0/256`<br>(`BCK = sys/6`) | `0.00 ns` |
| core0 8x core1 2x NOS<br>44.1k / 88.2k | `90.400000 MHz`<br>(`1356M / (5×3)`) | 705,600 Hz | `+921.20 ppm`<br>(`+1.59 cent`) | `1 + 0/256`<br>(`BCK = sys/2`) | `0.00 ns` |
| core0 8x core1 2x NOS<br>48k / 96k | `98.250000 MHz`<br>(`1572M / (4×4)`) | 768,000 Hz | `-549.32 ppm`<br>(`-0.95 cent`) | `1 + 0/256`<br>(`BCK = sys/2`) | `0.00 ns` |


NOSモードではFIR演算を行わないためCPU負荷が非常に軽く、低いクロックで動作します


---
## 🎧 対応DACチップ

- **TI PCM5102**
- **ESS ES9023P**
- **ESS ES9218PQ**

その他、32bit I²S インターフェースをサポートする DAC チップで使用可能です

---

## ⚙ 使用技術・構成

- **RP2350**（Raspberry Pi Pico2）
- **DMA + PIO による I²S 出力**
- **マルチコア処理**  
  - Core0：USB通信処理 + アップサンプリング処理  
  - Core1：アップサンプリング処理 + DMA + I²S 送信処理
- **アップサンプリング構成**  
  - Core0:FIRよる 8x 拡張
  - Core1:FIRによる 2x 拡張, またはBiQuad-IIR による 4x 拡張
- **USB制御**  
  - LUFAベースの USB Audio Class 実装
- **タイミング制御**  
  - timer 割り込み + バッファレートに応じたフィードバック制御

---

## 🔧 ビルド・使用方法

1. VisualStudioCode上でRaspbarryPiPico拡張機能をインストール・有効化してください
2. 本リポジトリをクローンしてください
3. VisualStudioCodeにてCompileを行ってください (コンパイルしたファイルはbuild/srcディレクトリに生成されます)
4. RaspberryPiPico2のBOOTSELボタンを押しながらRaspberryPiPico2をPCに接続してください
5. 書き込みが完了すると自動的にOS標準のUSBオーディオデバイスとして認識されます 

---

## 🔧 コンフィグレーション

RP2350(RaspberryPiPico2)上の仕様で可能な範囲で、出力ピンアサインおよびアップサンプリング設定を任意に変更できます。
変更する場合は、 src/common.h にある"User Configurable"項を編集してください  
　　
### ピンアサイン

デフォルトでは以下のようになっています (Seed XIAO RP2350推奨) 
  <img src="image/XIAO_RP2350_PIN.png" alt="RP2040 PORT" width="50%"> 

I2S
- I2S MCLK : GP2 (44.1/48kHz: fs x 512, 88.2/96kHz: fs x 256)
- I2S DATA : GP26
- I2S BCK  : GP27
- I2S LRCK : GP28 (I2S_SIDESET_BASE + 1)

MUTE
- MUTE PIN : GP7 LでMUTE解除（Combo384仕様） 

I2C (現在 Disable)
- SDA : GP6
- SCL : GP7

DAC ENABLE(現在 Disable)
- DAC ENABLE PIN : GP5

パワーモード切替(現在 Disable)
- POWERMODE SW PIN : GP0
パワーモード切替を使用する際は、ALWAYS_HIGH_POWERおよびALWAYS_LOW_POWERをfalseにしてください。
(LOW_POWERモードを使用する構成の場合、768kHz/705.6kHz以下を推奨します)

### アップサンプリング設定

デフォルトでは 384kHz/352.8kHz になっています。

| 出力サンプルレート | CORE0_UP_RATIO_HP | CORE1_UP_RATIO_HP |
| ------------------ | ----------------- | ----------------- |
| 1536kHz/1411.2kHz  | 8                 | 4                 |
| 768kHz/705.6kHz    | 8                 | 2                 |
| 384kHz/352.8kHz    | 8                 | 1                 |
| 192kHz/176.4kHz    | 4                 | 1                 |

---


## 📚 ライセンス

MIT License  
Copyright 2025 ArqAlice  
Modified by Takazine 2026

---

## 📝 参考文献
- [トランジスタ技術 2025年9月号](https://toragi.cqpub.co.jp/magazine/202509/)
- [Interface ラズパイPico DAC特設ページ](https://interface.cqpub.co.jp/pico_dac/)
- [USB Audio Class 1.0 Spec (USB.org)](https://www.usb.org/documents)