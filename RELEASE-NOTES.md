# Outfit Gallery 2.3.2

## 2.3.2の更新内容

- ゲーム中に登録武器を写真から選べる「武器ランチャー」を追加しました。表示中はゲーム時間を停止し、戦闘中も選択できます。
- 武器タブの「ランチャー」から使用する写真を登録・並べ替えできます。右クリック、または右の写真を左の一覧へ戻すドラッグで登録解除できます。
- 起動キー、パッド長押し、選択後に閉じる、通常／縦長、列数、背景の不透明度、位置・大きさ、武器名ポップアップを独立設定できます。
- 通常側と独立したランチャー専用の不足装備追加設定を追加しました。
- 通常・ランチャーそれぞれに独立した弾薬補充設定を追加しました。初期オフで、登録した矢・ボルトを所持20本まで不足分だけ補充します。追加弾薬は回収せず持ち物に残ります。
- Start / Menuで、追加した武器タブを表示順に巡回できるようにしました。
- メインの不足装備・弾薬設定を「登録キー設定」の直下へ移動し、説明と日本語表示を改善しました。
- 生成武器に予約済み識別番号が再利用されて変更が止まる問題を修正しました。調査用の細かな識別ログは詳細ログ設定が有効な場合だけ出力します。

## Changes in 2.3.2

- Added a photo-based Weapon Launcher for registered weapon sets. Game time pauses while it is open, including during combat.
- Choose Launcher from the Weapons tab to add and arrange photos. Right-click a placed photo, or drag it back to the left list, to remove its launcher registration.
- Independent settings cover keyboard/gamepad activation, gamepad hold duration, close after selection, Normal/Portrait layout, columns, background opacity, window position/size and weapon-name popups.
- Added a launcher-specific option for adding missing weapons and shields, independent of the normal gallery setting.
- Added separate ammunition top-up options for the normal gallery and launcher. Both default OFF. Registered arrows/bolts are topped up to 20 carried, adding only the deficit. Added ammunition stays in inventory and is not reclaimed.
- Start / Menu now cycles through weapon tabs in display order.
- Moved the main missing-equipment and ammunition settings directly below Capture keys and improved help text and Japanese localization.
- Fixed generated weapon identity failures caused by reuse of reserved IDs. Detailed identity diagnostics now follow the detailed logging setting.

既存の写真・セット・設定を引き継げます。ゲームを終了して更新し、カスタムINI・生成データ・対になる.ess/.skseを保持してください。

Existing photos, presets and settings are retained. Update with the game closed and preserve your custom INI, generated data and matching .ess/.skse files.
