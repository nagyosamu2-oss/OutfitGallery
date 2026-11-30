# OutfitGallery 2.3.3-bound-switch-test1

2026-11-30 / DLL metadata 2.3.4.10（試験版の識別用）

召喚武器を装備した状態から、ランチャー・通常の武器セット選択で別の装備へ
切り替えると「召喚武器は唱える前に登録してください。」で止まる問題の修正版です。
復元用スナップショットにも登録時の制約を使っていたことが原因でした。

通常の武器セット切り替えだけは、一時的な召喚武器を復元対象から外します。
召喚弓に付随する現在の弾薬も保存しません。通常の武器・盾・手の魔法は
これまで通り保持します。切り替え前の計画・生成段階で失敗した場合には
手の復元処理を行わず、まだ持っている召喚武器を解除しません。
ネイティブの持ち替え開始後に失敗した場合、召喚武器そのものは復元できません。
召喚武器を再生成したり、元の魔法を自動で唱えたりはしません。

登録と、元の武器を完全に戻す必要がある試着の制限は維持しています。
召喚武器の登録は、唱える前に元の魔法を手に装備して行ってください。

確認していただきたい項目：
- 召喚片手武器・両手武器 → 通常の片手武器・両手武器。
- 召喚弓 → 通常の弓＋登録した矢（召喚矢が混ざらないこと）。
- 召喚武器 → 登録済みの手の魔法。
- 発動済み召喚武器の新規登録は、従来通り案内が出ること。

PNG Icon Injector はアイコン表示用の任意導入です。
SkyUI/PNGII素材や SKSE Menu Framework の設定ファイルは同梱していません。
旧公開用ZIPは保持しています。自動配置・ゲーム起動・Git同期・公開は未実施です。

A committed weapon-set change may now discard a held bound weapon instead of
rejecting the change while capturing rollback equipment. Temporary bound gear,
including ammunition accompanying a bound bow, is excluded from that rollback.
Registration and recoverable try-on remain strict. No bound gear is regenerated
or recast. After native hand changes begin, a dismissed bound weapon cannot be
restored on failure. Gameplay verification of this trial is pending.
