# Outfit Gallery 2.3.0（r3）

## r3で反映した改善

- 武器割り当て画面の左右の写真順をメインと同じルールへ統一。新しく撮った衣装や武器が末尾へ回る問題を修正し、既存の手動順は維持します。
- 写真左下の登録武器マークを、差分番号と同じサイズ・不透明度の黒背景と白い剣へ変更し、一覧での視認性を改善しました。
- 両方ともユーザー実機確認済みです。着替え・モデル更新・回収処理に追加変更はありません。

## Improvements included in r3

- Match both assignment lists to the main gallery's ordering rule. Newly captured photos no longer fall behind saved positions; existing manual order is preserved.
- Improve the linked-weapon marker with the same black background size and opacity as the variation count, plus a larger white sword.
- Adopt both user-confirmed changes without additional equipment/model-refresh/cleanup changes.


## r2で反映した追加UI

- 武器の割り当て画面の「通常／縦長」を、左右各ウインドウの上段右端へ移動しました。
- 「装備を探す」ボタンを残し、「選択武器で自動ソート」を初期OFFで追加しました。右の武器選択変更時だけ候補を更新し、OFF／検索順の解除で戻せます。割り当て自体は手動です。
- ユーザー実機確認済みの追加UIを採用しています。ゲームの着替え・モデル更新・回収処理に追加変更はありません。

## Additional UI included in r2

- Move assignment Normal/Portrait controls to the upper right of each pane.
- Retain Find outfits and add persistent Auto sort by selected weapon, OFF by default. Refresh candidates only for a changed selection or explicit button action; OFF/Reset clears candidate ordering. Assignments stay manual.
- Adopt the user-confirmed UI trial without additional equipment/model-refresh/cleanup changes.


## 更新内容（2.2.9から）

- 写真付き武器セットを追加。武器・盾の切り替え、衣装への関連付け、装備中セットの再選択解除に対応しました。
- 写真をクリック／ドラッグして武器を衣装へ割り当てる画面を追加。左右別の列数・通常／縦長、名前表示、登録ありを先頭にする表示、元プラグインからの衣装候補探しが使えます。
- 武器・盾の鍛冶強化を保存し、不足品を新しく生成する時に再現できます。武器の自作付呪再現は対象外です。所持品の性能・充填量は実物を維持します。
- 同名武器の個体選択、生成品の追跡・回収を改善。お気に入り・追加強化・自作付呪を保護し、名前・充填・毒だけを理由に生成武器や盾を残さないよう整理しました。
- 武器未登録の衣装へ変えた時に、武器付き衣装の前に持っていた元の武器へ戻す設定を追加しました。
- 武器用分類、整理画面でのタブ作成・編集・ドラッグ並べ替え、登録武器あり衣装の並べ替えに対応しました。
- おまかせに「武器のある装備」の絞り込みと限定抽選、「色違いを混ぜる」を追加しました。
- Bathing in Skyrim - Renewed連携と自動着替えの入浴用見た目枠、復帰待ち時間を追加しました。
- 「通常着替え時も重ね着を維持」を追加し、一体型スカート／尻尾の重複を改善しました。
- 不足装備の表示と編集を改善。関連付け情報の再利用、通常時の診断処理削減、盾付き衣装のモデル更新の重複削減を行いました。

既存の写真・衣装・設定を引き継げます。ゲーム終了中に更新し、カスタムINIと生成データ、対になる.ess/.skseを保持してください。新しい強化値を保存する場合だけ、強化状態でセットを登録・更新します。古い版へ戻す時は、対応する更新前データも復元してください。

内蔵ウィッグ色同期の追加は保留のままです。Hair Colour Sync NGは任意の推奨として案内します。

機能はユーザー確認済みの最終試験版を基準とし、公開版では識別番号・説明を整理しています。今回の主な実機確認環境は1.6.1170です。選択68テスト成功、既知の環境制約によるTrashVirtualPathSafetyの除外は継続します。詳細はREADMEとVALIDATION.mdを参照してください。

## Changes since 2.2.9

- Add photo-based weapon sets: weapons/shields, outfit links and repeat-selection unequip.
- Add the visual assignment editor with click/drag assignment, independent pane columns and Normal/Portrait controls, name visibility, registered-first browsing and source-plugin outfit suggestions.
- Save and reproduce weapon/shield smithing for newly generated missing items. Custom weapon enchantment reproduction is excluded; owned properties and charge are preserved.
- Improve duplicate-item identity and generated-item cleanup. Protect favorites, added smithing and added custom enchantments; names, charge or poison alone no longer retain generated weapons/shields.
- Add return to original weapons when manually selecting an unlinked outfit.
- Add weapon categories, organizer tab creation/editing/drag ordering and linked-outfit prioritization.
- Add Equipment with weapons filtering/restricted random draws and Mix color variants.
- Add Bathing in Skyrim - Renewed integration, bathing appearance assignments and recovery delay.
- Add Keep transmog during normal outfit changes and fix duplicated tails on combined skirt/tail pieces.
- Improve missing-item editing; cache link metadata, gate verbose diagnostics and coalesce redundant clothing/shield model refreshes.

Keep existing photos, outfits, settings, customized INI and paired .ess/.skse saves. Exit Skyrim before updating. Register/update improved items to save previously unrecorded smithing. Downgrading requires corresponding pre-update data backups.

Built-in wig-color synchronization remains deferred; Hair Colour Sync NG is optional. This release retains the final user-confirmed trial functionality with cleaned release identity/docs. Main new-feature gameplay verification is on 1.6.1170. All 68 selected tests passed; TrashVirtualPathSafety remains excluded for the known environment limitation. See README and VALIDATION.md.
