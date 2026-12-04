# Outfit Gallery 2.3.3 — 2026-11-30

## 2.3.2からの更新内容

- 同じ片手剣・短剣などを左右に登録した二刀流セットの復元を改善しました。登録した2本を特定できない場合、不足装備の追加がONなら左右とも別個体の武器を生成し、左右それぞれの保存した強化値を再現します（保存強化の再現設定に従います）。通常入手した私物を生成品として扱わず、生成した個体を識別して回収します。
- メインの「登録キー設定」と自動着替えのキー設定を、現在のキー・変更・サブキーを見分けやすいコンパクトな並びへ整理しました。詳細説明は［？］から確認できます。従来のShift／Ctrl／Altとの組み合わせも引き継ぎ、再登録は不要です。
- ランチャー設定の機能説明を短くし、詳しい操作を［？］へまとめました。作成済みの武器タブを表示し、クリック／LB・RB（L・R）で左の写真一覧を絞り込めます。右のランチャーページ・配置は独立しています。
- 召喚武器を装備中に、ランチャーから別の武器・魔法へ切り替えられない問題を修正しました。発動済み召喚武器そのものの新規登録は対象外で、元の魔法を唱える前に登録します。
- 武器セットに左右の魔法を登録できるようになりました。通常の「武器セットを登録」はシャウト／パワーを含めず、隣の「武器＋シャウト登録」で明示的に登録します。
- 未習得・利用不可の魔法やシャウト／パワーだけを飛ばし、利用できる部分を反映します。飛ばした名前は1回の通知へまとめ、全部使えない場合は現在の装備を維持します。
- 「武器セットにない手の魔法を解除」を追加し、両手魔法から片手武器へ切り替えた際の解除処理を修正しました。ランチャー設定にあり、通常の武器セット選択にも共通で適用します。
- ランチャーにページの追加・名前変更・削除と、最後に開いたページの記憶を追加しました。複数ページ時は見出しと左右ボタンを表示し、パッドLB/RBで切り替えます。1ページだけならゲーム中の見出しは隠れます。
- メニュー起動・自動着替え切替・ランチャー起動に、キーボード／ゲームパッドのサブキーを追加しました。同じボタンを単独の長押しと組み合わせ操作に使えます。
- アイコンは任意対応です。SVG and PNG Icon Injectorの標準素材が導入・有効化されている場合、左右の魔法とシャウト／パワーの目印を一覧・整理・ランチャーに表示します。素材は同梱せず、未導入でも他の機能は使えます。
- 自動着替えで、通常タブからランダム抽選するカードを場所・条件へ割り当てられます。通常着替え・重ね着に対応し、ランダム指定では紐づけた武器セットを適用しません。
- おまかせ試着の「頭装備をランダムに含める」を追加しました。「空きスロット」「色違い」「頭装備」「武器も選ぶ」の設定を再起動後も保存します。
- ランチャーの登録弾薬・魔法・シャウト／パワーの名前表示、サブキー設定の並びと表記、不透明度の扱いを改善しました。召喚武器は唱える前に登録する案内を追加しました。
- セット装備の展開中にBを押すと、メニュー全体ではなく展開だけ閉じるよう修正しました。長押し・サブキー・遅延入力による二重処理も防ぎます。Aの操作は維持しています。

## Changes since 2.3.2

- Improved recovery of same-base dual-wield sets, including swords and daggers. If the registered pair cannot be identified and missing-equipment generation is enabled, two distinct new instances are generated. Each hand uses its saved smithing value under the existing reproduction option. Existing possessions are not claimed as generated items; verified generated instances are reclaimed individually.
- Streamlined Gallery Capture keys and automatic-outfit shortcut settings with current-key buttons, separate optional subkeys and [?] help. Existing Shift/Ctrl/Alt combinations are preserved without rebinding.
- Launcher settings now show a concise overview and a [?] help popup. Existing weapon-category tabs filter the left catalog by click or LB/RB (L/R), independently of the right launcher page and placed photos.
- Fixed switching away from a held bound weapon through weapon-set selection or the launcher. Registration of a temporary summoned weapon remains unsupported; register its original spell before casting.
- Weapon sets now record left/right hand spells. Register weapon set excludes shouts/powers; the adjacent Register weapons + shout button includes the selected voice ability explicitly.
- Unlearned or unavailable spells/shouts/powers are skipped while usable parts apply. One notification lists skipped names. If nothing is usable, current equipment is retained.
- Added Unequip spells outside the weapon set and fixed hand-specific clearing when switching from two spells to a one-handed weapon. This shared manual-selection setting is in Launcher options.
- Added launcher pages with create, rename, delete and last-page memory. Multiple pages show a heading and arrows; gamepad LB/RB cycles pages. One page keeps the simple in-game appearance.
- Added keyboard/gamepad subkeys for Gallery activation, automatic-outfit toggling and Launcher activation. A button can serve as a standalone hold and as a combination prefix.
- Optional spell/voice badges use standard user-installed SVG and PNG Icon Injector assets in the gallery, organizer and launcher. Artwork is not bundled. All other features remain usable without that optional mod.
- Added automatic random outfits from normal gallery tabs, for both normal equipment and transmog. Assign a dice card to a condition; random assignments apply clothing only and exclude linked weapon sets.
- Added random headgear inclusion to random try-on. Fill empty slots, Mix colors, Randomize head equipment and Include weapons preferences persist across restarts.
- Improved registered-ammo, spell and voice names in popups, subkey layout/labels, and background-opacity handling. Bound-weapon guidance now explains registering before casting.
- B closes an expanded outfit group before closing Gallery, including shared hold/subkey bindings and delayed duplicate input. A behavior is unchanged.

## 更新について / Updating

Skyrimを終了して更新し、既存の写真・プリセット・設定・対になる.ess/.skseを保持してください。
SVG and PNG Icon Injectorはアイコン表示だけの任意対応です。素材・同MODのDLL・SMF設定ファイルは同梱しません。
ページ設定の移行に備え、更新前のWeaponLauncher.jsonを保存してください。

Exit Skyrim before updating. Preserve existing captures, presets, settings and matching .ess/.skse saves.
SVG and PNG Icon Injector is optional for badges only. No artwork, its DLL or SMF settings file is bundled.
Back up WeaponLauncher.json before the pages-schema migration.
