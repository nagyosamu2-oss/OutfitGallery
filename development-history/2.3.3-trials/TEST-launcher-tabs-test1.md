# OutfitGallery 2.3.3-launcher-tabs-test1

2026-11-30 / DLL metadata 2.3.4.11（試験版の識別用）

ランチャー設定画面を整理しました。

- 説明は「ランチャーに画像を置いて、ゲーム中ショートカットで武器の切り替え」に短縮。
- 隣の［？］を押すと、追加・並べ替え・解除・位置と大きさの保存・ショートカットの説明を表示。
- 説明の下に、左の画像一覧用の「武器」タブと作成済みの武器タブを表示。
- クリック、またはLB/RB（L/R）でタブを巡回して左の一覧を絞り込み。
- タブ変更時は左のスクロールを先頭へ。右のページと配置済み写真はそのまま。
- 右のランチャーページは従来どおり上段のページボタンから選択。
- ゲーム中のLB/RBは従来どおりランチャーのページ移動。
- ヘルプ・名前変更などのポップアップ中、文字入力中、キー割り当て中はタブ移動を抑止。

召喚武器からの切り替え修正は、ユーザーのゲーム内確認済みの内容を保持しています。
このUI試験版のゲーム内表示・実機パッド確認は未実施です。

確認項目：
1. 短い説明と［？］の内容が読みやすいこと。
2. 作成済みの武器タブだけが表示され、写真が分類に沿って絞り込まれること。
3. L/Rで左のタブが移動し、右のページ・写真配置が変わらないこと。
4. 絞り込み後も追加・並べ替え・登録解除が使えること。

PNG Icon Injector はアイコン表示用の任意導入です。素材は同梱していません。
SMF設定ファイルも同梱していません。旧ZIPは保持しています。
自動配置・ゲーム起動・Git同期・公開は未実施です。

Launcher editor: concise overview and a clickable [?] help popup, followed by
catalog tabs for all weapons and existing custom weapon collections. Clicking a
tab or pressing LB/RB filters only the left catalog. Placed photos and launcher
pages are independent. Popup, text-entry and binding capture suppress tab input.
The user-confirmed bound-weapon switching fix is retained unchanged.
