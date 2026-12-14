// 先頭の作品がトップの表紙になります。画像・映像・コードは works/各id/ に保存。
const works = [
  {
    id: 'drift', title: '月の渡し', ai: 'ChatGPT', language: 'Python',
    image: 'Moon.jpg', cover: 'Cover.jpg', files: ['Moon.py'],
    alt: '深い青緑の山あい。満月が映る湖を、灯りをともした小舟が渡る。',
    caption: '湖に落ちた月明かりを、小さな舟が横切ります。空と山を上下に映し返し、波の高さに合わせて少しずつずらしました。',
    jumps: [['月と雲',25],['針葉樹の尾根',43],['水面の反射',63],['舟の灯り',80]]
  },
  {
    id: 'dusk', title: '夕凪の東京', ai: 'ChatGPT', language: 'Python',
    image: 'Dusk.jpg', files: ['Dusk.py'],
    alt: '夕空に浮かぶ東京タワーとビル群。窓の明かりが川面で揺れている。',
    caption: '夕暮れの空を鳥の群れが横切り、川沿いのビルに明かりがともります。窓ごとに点灯の確率と光の色を変えています。',
    jumps: [['夕空',10],['ビルの窓',23],['川面の揺らぎ',93],['鳥の群れ',101]]
  },
  {
    id: 'rain', title: '雨あがりの窓', ai: 'ChatGPT', language: 'C++ / Python',
    image: 'still.jpg', video: 'loop.mp4', duration:'0:10', files: ['rain.cpp','sound.py','render.sh','README.md'],
    alt: 'ガラスについた雨粒を通して、遠くの信号や車のライトが丸くにじむ。',
    caption: 'ガラスを伝う雨粒の中に、街の光が小さく映ります。水の厚みから光の曲がり方を計算しました。雨音もコードで合成しています。',
    jumps: [['街の光',85],['水滴',305],['光の屈折',370],['雨音',42,1]]
  }
]
