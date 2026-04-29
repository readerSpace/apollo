# Apollo 再突入シミュレーション利用ガイド

このディレクトリには、Apollo 11 風の大気圏再突入を簡易モデルで計算する C プログラム一式が入っています。
現在の実装は、飛行経路角の時間変化、揚力とバンク角制御、衝撃層輻射の抑制、2 層 TPS 熱伝導、アブレータ厚み減少を含む改良版です。

## 1. 主なファイル

- `main.c`: シミュレーション本体と時間積分
- `config.c`, `config.h`: 既定値と設定ファイル読込
- `atmosphere.c`: 指数大気モデル
- `dynamics.c`: 運動方程式
- `guidance.c`: バンク角制御と飛行経路角目標
- `heatflux.c`: 対流加熱、衝撃層輻射、放射冷却、アブレーション
- `thermal_1d.c`: 熱防護材内部の 1D 熱伝導
- `output.c`: CSV 出力
- `apollo_input.cfg`: 初期データと定数の入力ファイル
- `plot.gp`: シミュレーション結果の可視化
- `compare_reference.py`: 参考データとの比較
- `tests/test_validation.py`: 自動テスト
- `tests/physics_checks.c`: 関数レベルの物理整合チェック

## 2. 初期データと定数

プログラムは既定で `apollo_input.cfg` を読み込みます。
ファイル形式は `[section]` ごとの `key = value` です。

### 2.1 simulation

シミュレーションの実行条件です。

| キー | 意味 |
| --- | --- |
| `time_step` | 時間刻み `dt` [s] |
| `max_time` | 最大計算時間 [s] |
| `output_filename` | 出力 CSV ファイル名 |

### 2.2 environment

環境定数です。

| キー | 意味 |
| --- | --- |
| `g0` | 地表重力加速度 [m/s^2] |
| `re` | 地球半径 [m] |
| `rho0` | 海面大気密度 [kg/m^3] |
| `h_scale` | 指数大気のスケールハイト [m] |
| `sigma` | Stefan-Boltzmann 定数 [W/m^2/K^4] |
| `reference_sound_speed` | Mach 数算出に使う代表音速 [m/s] |

### 2.3 initial

初期条件です。

| キー | 意味 |
| --- | --- |
| `altitude_ft` | 初期高度 [ft] |
| `velocity_ftps` | 初期速度 [ft/s] |
| `gamma_deg` | 初期飛行経路角 [deg] |
| `surface_temperature_k` | 初期表面温度 [K] |

### 2.4 vehicle

機体の空力・寸法パラメータです。

| キー | 意味 |
| --- | --- |
| `mass_kg` | 初期質量 [kg] |
| `cd` | 抗力係数 |
| `ld_ratio` | 揚抗比 |
| `area_m2` | 基準面積 [m^2] |
| `nose_radius_m` | ノーズ半径 [m] |

### 2.5 heating

加熱と表面エネルギー収支に関する定数です。

| キー | 意味 |
| --- | --- |
| `sutton_graves_k` | Sutton-Graves 係数 |
| `heat_calibration` | 対流熱流束の補正係数 |
| `shock_layer_rad_coeff` | 衝撃層輻射の係数 |
| `shock_layer_rad_rho_exp` | 衝撃層輻射の密度指数 |
| `shock_layer_rad_v_exp` | 衝撃層輻射の速度指数。Phase 2 では過大評価を避けるため 4.0 を既定値に使用 |
| `shock_layer_rad_max_ratio` | 対流熱流束に対する輻射上限制限 |
| `surface_emissivity` | 表面放射率 |
| `heat_absorptivity` | 表面吸収率 |

### 2.6 tps

熱防護材の物性値です。Phase 3 では表面アブレータと背後断熱材の 2 層を設定できます。

| キー | 意味 |
| --- | --- |
| `ablator_thickness_m` | アブレータ初期厚み [m] |
| `ablator_conductivity_w_m_k` | アブレータ熱伝導率 [W/m/K] |
| `ablator_density_kg_m3` | アブレータ密度 [kg/m^3] |
| `ablator_specific_heat_j_kg_k` | アブレータ比熱 [J/kg/K] |
| `insulation_thickness_m` | 断熱層厚み [m] |
| `insulation_conductivity_w_m_k` | 断熱層熱伝導率 [W/m/K] |
| `insulation_density_kg_m3` | 断熱層密度 [kg/m^3] |
| `insulation_specific_heat_j_kg_k` | 断熱層比熱 [J/kg/K] |

従来の `thickness_m` / `conductivity_w_m_k` / `density_kg_m3` / `specific_heat_j_kg_k` も後方互換として受け付けますが、Phase 3 ではアブレータ層の値として解釈されます。

### 2.7 ablation

アブレーションモデルの設定です。

| キー | 意味 |
| --- | --- |
| `onset_temperature_k` | アブレーション開始温度 [K] |
| `full_rate_temperature_k` | 最大効率到達温度 [K] |
| `efficiency` | 利用効率 |
| `heat_of_ablation_j_kg` | アブレーション潜熱 [J/kg] |
| `min_mass_ratio` | 初期質量に対する最小質量比 |

### 2.8 guidance

飛行経路角目標とバンク角制御の設定です。

| キー | 意味 |
| --- | --- |
| `pullup_start_alt_m` | 引き起こし開始高度 [m] |
| `reentry_start_alt_m` | 再降下フェーズ開始高度 [m] |
| `final_descent_alt_m` | 最終降下フェーズ開始高度 [m] |
| `entry_gamma_target_deg` | 初期目標飛行経路角 [deg] |
| `skip_gamma_target_deg` | スキップ上昇時の目標飛行経路角 [deg] |
| `reentry_gamma_target_deg` | 再突入時の目標飛行経路角 [deg] |
| `final_gamma_target_deg` | 最終降下時の目標飛行経路角 [deg] |
| `bank_deadband_deg` | バンク反転のデッドバンド [deg] |
| `capture_alt_m` | capture phase 判定高度 [m] |
| `capture_q_dyn_pa` | capture phase 判定動圧 [Pa] |
| `lift_up_g_load` | lift-up へ切り替える G 負荷しきい値 [g] |
| `target_downrange_m` | 目標ダウンレンジ [m] |
| `range_deadband_m` | range control のデッドバンド [m] |

### 2.9 コンパイル時に残る定数

`THERMAL_NODE_COUNT` だけは `config.h` のコンパイル時定数です。
これは熱伝導ソルバの固定長配列サイズに使っているため、変更時は再ビルドが必要です。

## 3. プログラムの使用方法

### 3.1 ビルド

PowerShell でワークスペース直下に移動し、次を実行します。

```powershell
gcc main.c aero.c config.c atmosphere.c heatflux.c dynamics.c guidance.c output.c thermal_1d.c -lm -o apollo_heat.exe
```

### 3.2 実行

既定の設定ファイルを使う場合:

```powershell
.\apollo_heat.exe
```

任意の設定ファイルを指定する場合:

```powershell
.\apollo_heat.exe apollo_input.cfg
```

別ケースを作る場合:

```powershell
Copy-Item apollo_input.cfg case_skip.cfg
.\apollo_heat.exe case_skip.cfg
```

### 3.3 出力ファイル

既定では `apollo_heat.csv` が生成されます。
主な列は次のとおりです。

| 列名 | 意味 |
| --- | --- |
| `time_s` | 時間 [s] |
| `altitude_km` | 高度 [km] |
| `downrange_km` | ダウンレンジ [km] |
| `velocity_m_s` | 速度 [m/s] |
| `gamma_deg` | 飛行経路角 [deg] |
| `rho` | 大気密度 [kg/m^3] |
| `mach` | Mach 数 |
| `drag_N` | 抗力 [N] |
| `lift_N` | 揚力 [N] |
| `q_conv_W_m2` | 対流熱流束 [W/m^2] |
| `q_rad_in_W_m2` | 衝撃層輻射加熱 [W/m^2] |
| `q_rerad_W_m2` | 表面の再放射冷却 [W/m^2] |
| `q_net_W_m2` | 正味熱流束 [W/m^2] |
| `surface_T_K` | 表面温度 [K] |
| `back_T_K` | 背面温度 [K] |
| `q_ablation_W_m2` | アブレーションによる熱流束シンク [W/m^2] |
| `mass_kg` | 残存質量 [kg] |
| `q_dyn_Pa` | 動圧 [Pa] |
| `CL` | 揚力係数 |
| `CD` | 抗力係数 |
| `LD` | 揚抗比 |
| `bank_angle_deg` | バンク角 [deg] |
| `g_load` | 機体加速度 [Earth-g] |
| `ablator_thickness_m` | 残存アブレータ厚み [m] |
| `ablated_mass_kg_m2` | 面積あたりの累積アブレーション質量 [kg/m^2] |

## 4. テスト方法

### 4.1 実行コマンド

```powershell
.\.venv\Scripts\python.exe -m unittest tests.test_validation -v
```

### 4.2 テスト内容

- `gcc` によるビルドが通ること
- 関数レベルで密度と対流加熱の基本関係が正しいこと
- 出力 CSV に `NaN` や `inf` が含まれないこと
- 高度低下に対して密度が増加すること
- 対流熱流束ピークが中高高度に現れること
- 表面温度、背面温度、速度が非負であること
- アブレータ厚みが単調に減少し、背面温度ピークが表面温度ピークより遅れること
- 終了条件のいずれかに到達して停止すること
- `dt` を半分にしても主要指標が大きく崩れないこと

### 4.3 gcc の探索方法

テストはコンパイラを次の順で探索します。

1. 環境変数 `CC` または `GCC`
2. `PATH` 上の `gcc` または `cc`
3. `MSYSTEM_PREFIX/bin/gcc.exe`
4. 一般的な Windows の MinGW/MSYS2 配置

`gcc` の場所が特殊な環境では、事前に `CC` を設定してください。

```powershell
$env:CC = "D:\toolchains\mingw64\bin\gcc.exe"
.\.venv\Scripts\python.exe -m unittest tests.test_validation -v
```

### 4.4 補足

現在のモデルは skip 誘導を含むため、「高度が単調減少する」はテスト対象から外しています。

## 5. シミュレーション結果の表示方法

### 5.1 gnuplot で標準プロットを表示する

シミュレーション実行後に次を実行します。

```powershell
gnuplot -persist plot.gp
```

このコマンドでは、プロット表示後にウィンドウを閉じるまで画面を保持します。非対話で構文確認だけしたい場合は次を使います。

```powershell
gnuplot -e "plot_pause=0; plot_terminal='dumb'; load 'plot.gp'; exit"
```

表示環境によっては既定サイズが大きすぎて描画に失敗することがあります。その場合は表示サイズを明示して実行してください。

```powershell
gnuplot -e "plot_terminal='windows size 1200,900'; load 'plot.gp'"
```

`plot.gp` では 3 x 3 のダッシュボードを表示します。

- 高度に対する熱流束
- 時間に対する熱流束
- 高度履歴
- 速度履歴
- 表面温度と背面温度
- G 負荷
- バンク角
- アブレータ厚み
- 累積アブレーション質量

Phase 2 では、`q_rad_in` と `q_rerad` を分離して表示します。`q_rad_in` は 0.2 `q_conv` を上限とし、過大な衝撃層輻射ピークを抑えています。Phase 3 ではさらに `ablator_thickness_m` と `ablated_mass_kg_m2` を追加し、TPS の消耗を追跡します。

### 5.2 CSV を直接確認する

先頭数行だけ確認する場合:

```powershell
Get-Content apollo_heat.csv -TotalCount 5
```

### 5.3 参考データとの比較表示

Apollo 11 の参考値と比較する場合は、まずシミュレーションを実行し、その後に比較スクリプトを走らせます。

```powershell
.\.venv\Scripts\python.exe compare_reference.py --simulation apollo_heat.csv
```

生成される主なファイルは次のとおりです。

- `comparison/reference_summary.csv`
- `comparison/reference_time_series.csv`
- `comparison/reference_comparison.md`
- `comparison/compare_reference.gp`

比較レポートを読む場合:

```powershell
Get-Content comparison/reference_comparison.md
```

比較プロットを表示する場合:

```powershell
gnuplot -persist comparison/compare_reference.gp
```

### 5.4 出力ファイル名を変更した場合

`apollo_input.cfg` の `output_filename` を変更した場合は、比較時にも同じファイル名を指定してください。

```powershell
.\.venv\Scripts\python.exe compare_reference.py --simulation my_output.csv
```

## 6. 関連ドキュメント

- `INPUT_CONFIG.md`: 設定ファイル形式の詳細
- `REFERENCE_COMPARISON.md`: 参考データ比較の詳細手順
- `初期設計書.md`: 初期仕様
- `設計書2.md`: 改良設計
