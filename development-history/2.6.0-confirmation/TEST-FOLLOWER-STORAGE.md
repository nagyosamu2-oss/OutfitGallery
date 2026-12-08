# Follower storage trial / フォロワー設定保存の試験版

2.6.0-follower-storage-test1 (DLL metadata 2.6.0.1), based on the prepared 2.6.0 release.

## 日本語

- フォロワーの配置・自動着替え設定は最大256人分を保存します。自動着替えをONにできるのは従来通り最大2人です。一時停止中もONの人数に含みます。
- 登録一覧のONを外すと、配置を残したまま有効枠を空けられます。「保存設定を削除」はセーブ内と共有ファイルの設定を削除します。
- OFFのフォロワーは通常の自動着替え判定・装備処理から除外します。設定保存・読み込み・一覧表示には人数に応じた処理があります。重ね着のモードも、使うときまで保存データだけで待機します。
- 同じフォロワーの配置を新しいセーブへ引き継ぐ仕組みを維持しています。読み込んだセーブ内の既存設定を優先し、固定参照の一致を確認します。動的生成フォロワーはセーブ内のみです。
- 保存済みのOFF設定は、同行していない・3D未読み込みの固定参照でも一覧へ復元できます。ON設定の自動復元は、従来通り読み込み済みの同行フォロワーが対象です。復元元にONが3人以上あっても、3人目以降の配置は保持してOFFにします。

### ゲーム内確認

1. 2人をONにしたまま、3人目へ写真を割り当てる。3人目はOFFで保存でき、2人の自動着替えが継続すること。
2. 3人目のONは拒否されても配置が残ること。先に1人をOFFにすると3人目をONにできること。
3. OFF→ON、セーブ→ロード、別のセーブで同じフォロワーを使う場合にも配置が残ること。
4. 不要な保存設定を削除すると、そのフォロワーだけ一覧と共有保存から消えること。

MSVCビルドと自動テストの結果は同梱のBUILD-CHECKSを参照してください。この試験版のゲーム内動作は未確認です。旧版は登録設定を2人までしか読み込まないため、この試験版で保存したセーブを旧版で上書きすると追加設定を失う可能性があります。旧版へ戻す場合は試験前のセーブを使ってください。

## English

Save assignments/settings for up to 256 followers; automatic outfits may be ON for at most two, including paused followers. OFF retains assignments and frees an enabled slot. Delete saved settings removes both the current-save entry and its shared default. Disabled followers do not run automatic outfit evaluation/equipment processing. Storage, loading and expanded-list rendering still have bounded costs.

Existing save settings take precedence over shared defaults. Stable reference and NPC-base matching remains required; dynamically spawned actors stay save-specific. Disabled profiles can be restored without loaded/accompanying actors. Enabled profiles wait for loaded/accompanying actors. Excess enabled profiles are retained as OFF rather than discarded. Stored transmog modes are applied on use instead of creating a resident transmog actor entry for every stored follower.

In-game validation is pending. Test saving a third OFF follower while two are ON, capacity rejection without data loss, switching OFF/ON, save/load and new-save restoration, and individual deletion. Older builds load only two follower registrations; use a pre-test save when reverting.
