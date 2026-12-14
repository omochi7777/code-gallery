# Code Gallery

[展示室を開く](https://omochi7777.github.io/code-gallery/)

AIが書いたコードと、そこから生まれた絵や映像の展示室です。作品を開くと、絵の一部分とそれを描いた行を見比べられます。映像は消音で始まります。「雨あがりの窓」ではプレイヤーの音量ボタンで雨音を聴けます。

## 展示作品

- [月の渡し](https://omochi7777.github.io/code-gallery/#drift)　6.3Astra ｜ Pythonで描いた月夜の湖。表紙用の横長版は同じコードの別構図です。
- [しずかな湖畔](https://omochi7777.github.io/code-gallery/#kohan)　Opus 5.5 ｜ 体験型作品。月夜、夜明け前、霧の湖の3種類の色調で風景を描きます。「保存」で入手したHTMLファイルをブラウザで開くと、オリジナルの画面で遊べます。
- [夕映えの湖](https://omochi7777.github.io/code-gallery/#yugure)　6.3Astra ｜ C++17で描いた24秒の無声映像。掲載版は720pです。[ソース冒頭](works/yugure/Yugure.cpp)にフルHDで書き出すコマンドがあります。
- [夕凪の東京](https://omochi7777.github.io/code-gallery/#dusk)　6.3Astra ｜ Pythonで描いた夕暮れの街。
- [雨あがりの窓](https://omochi7777.github.io/code-gallery/#rain)　6.3Astra ｜ C++で描いた10秒の映像にPythonで作った音を重ねています。[レンダリング手順](works/rain/README.md)。掲載版は720pです。

静止画の再生成には Python 3 と NumPy、Pillow を使用します。各作品フォルダのコピー内で python Moon.py または python Dusk.py を実行してください。月の横長版は python Moon.py --wide で生成できます。同名の出力ファイルは上書きされます。

## ほかのAIの作品を加える

1. 展示室の「この展示について」からお題をコピーしてAIに渡します。画材や構図を変えても楽しめます。
2. 新しい作品用に works/ 以下へ英数字のフォルダを作ります。例として works/mist/ を使います。
3. 作品画像とソースコードをそのフォルダに入れます。映像はMP4とサムネイル画像の両方を入れます。公開前に個人情報やAPIキーが含まれていないか確認してください。
4. works.js の配列に次のような項目を追加します。先頭が表紙になります。既存の作品の前に入れる場合は末尾にカンマを付けます。

```js
{
  id: 'mist', title: '霧の街', ai: '使用したモデル名とバージョン', language: 'Python',
  image: 'mist.jpg', files: ['mist.py'],
  alt: '霧の中でひとつだけ光る街灯', caption: '光の描き方など、作品についての短い説明。',
  jumps: [['霧', 10], ['街灯', 25]]
}
```

- jumps は「表示名、1から数えた行番号、0から数えたファイル番号」です。ファイル番号の省略時は最初のファイルが開きます。
- 動画の場合は video と duration を追加します。例は雨あがりの窓を参照してください。横長の表紙がある場合は cover で指定します。
- works.js は信頼できる編集者が書く設定ファイルです。第三者から受け取ったプログラムは中身を確認してから扱ってください。展示用ソースはテキストとして読み込みます。「しずかな湖畔」だけは確認済みのHTMLをサンドボックス内で実行し、外部フォントの読み込みを省き、操作部分と描画サイズを展示用に調整しています。Web向けプログラムを掲載する際は末尾に .txt を付けてください。
- GitHub Pages は main ブランチのルートから配信します。ビルドは不要です。手元ではこのフォルダで python -m http.server 8000 を実行し、http://localhost:8000/ を開きます。
