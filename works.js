// 先頭の作品がトップの表紙になります。画像・映像・コードは works/各id/ に保存。
const works = [
  {
    id: 'drift', title: '月の渡し', ai: '6.3Astra', language: 'Python',
    image: 'Moon.jpg', cover: 'Cover.jpg', files: ['Moon.py'],
    alt: '深い青緑の山あい。満月が映る湖を、灯りをともした小舟が渡る。',
    caption: '湖に落ちた月明かりを、小さな舟が横切ります。空と山を上下に映し返し、波の高さに合わせて少しずつずらしました。',
    jumps: [['月と雲',25],['針葉樹の尾根',43],['水面の反射',63],['舟の灯り',80]]
  },
  {
    id: 'kohan', title: 'しずかな湖畔', ai: 'Opus 5.5', language: 'HTML / JavaScript',
    image: 'preview.jpg', interactive: true, files: ['Kohan.html.txt'],
    alt: '星のまたたく青い湖畔。針葉樹に囲まれた小屋の窓から暖かな光がこぼれている。',
    caption: '太い筆から細い筆へ、五段階で湖畔を描きます。「月夜」「夜明け前」「霧の湖」で同じ景色の色が変わります。「別の景色を描く」で新しい風景に出会えます。',
    jumps: [['三つの色調',63],['小屋の灯り',122],['湖の反射',125],['筆づかい',154]]
  },
  {
    id: 'yugure', title: '夕映えの湖', ai: '6.3Astra', language: 'C++',
    image: 'still.jpg', video: 'film.mp4', duration:'0:24', files: ['Yugure.cpp'],
    alt: '赤く染まった山々の間に日が沈み、湖を渡る鳥を岸辺の松が見送る。',
    caption: '湖を横切る鳥の群れ。岸辺の草が風になびき、日が沈むと蛍が光り始めます。紙の繊維や筆の跡も、一つひとつ数式で描いた24秒の無声映像です。',
    jumps: [['紙と筆跡',224],['湖面の波',271],['風に揺れる草',461],['渡る鳥',502],['蛍',544]]
  },
  {
    id: 'dusk', title: '夕凪の東京', ai: '6.3Astra', language: 'Python',
    image: 'Dusk.jpg', files: ['Dusk.py'],
    alt: '夕空に浮かぶ東京タワーとビル群。窓の明かりが川面で揺れている。',
    caption: '夕暮れの空を鳥の群れが横切り、川沿いのビルに明かりがともります。窓ごとに点灯の確率と光の色を変えています。',
    jumps: [['夕空',10],['ビルの窓',23],['川面の揺らぎ',93],['鳥の群れ',101]]
  },
  {
    id: 'rain', title: '雨あがりの窓', ai: '6.3Astra', language: 'C++ / Python',
    image: 'still.jpg', video: 'loop.mp4', duration:'0:10', files: ['rain.cpp','sound.py','render.sh','README.md'],
    alt: 'ガラスについた雨粒を通して、遠くの信号や車のライトが丸くにじむ。',
    caption: 'ガラスを伝う雨粒の中に、街の光が小さく映ります。水の厚みから光の曲がり方を計算しました。雨音もコードで合成しています。',
    jumps: [['街の光',85],['水滴',305],['光の屈折',370],['雨音',42,1]]
  }
]
