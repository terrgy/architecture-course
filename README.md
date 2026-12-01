# ПОС

ПОС is a C++20 console application for evaluating students against a rubric with configurable calculation policies.

## Build and run

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
./build/pos --help
```

A first configuration may download dependencies through CMake. The `pos` executable uses `./db.sqlite3` in its working directory by default. Put `--db FILE` or `--csv-dir DIR` before the command group to choose a different SQLite file or a CSV snapshot store.

```bash
./build/pos --db course.sqlite3 student list
./build/pos --csv-dir ./course-data student list
./build/pos evaluation record --help
```

Exit status `0` indicates success or help, `2` indicates invalid command-line arguments, and `1` indicates a failed operation. Errors go to stderr.

## Demonstration

From the project directory, set `POS` to the built executable and switch to a fresh directory. This gives the demonstration its own database and starts IDs at `1`.

```bash
POS="$PWD/build/pos"
cd "$(mktemp -d)"

"$POS" student add --name 'Ada Lovelace'
"$POS" student add --name 'Grace Hopper'
"$POS" rubric add --name Algorithms --max 30
"$POS" criterion add --rubric 1 --name Homework --max 10 --weight 1
"$POS" criterion add --rubric 1 --name Exam --max 20 --weight 3
"$POS" student list
"$POS" criterion list --rubric 1

"$POS" enrollment add --student 1 --rubric 1
"$POS" enrollment add --student 2 --rubric 1
"$POS" evaluation record --student 1 --rubric 1 --criterion 1 --score 8
"$POS" evaluation list --student 1 --rubric 1
"$POS" total show --student 1 --rubric 1
"$POS" total list --rubric 1
"$POS" total export --rubric 1 --output totals.csv
cat totals.csv
```

Ada earns `6 / 30` because Homework carries one of the four weight units and Exam has no recorded evaluation. Grace appears with `0 / 30` because she is enrolled. An empty rubric yields an unavailable total and blank score fields in CSV. Export creates a new file and reports an error if the destination already exists.

## CLI design

CLI11 provides the command tree, option parsing, and help. Each leaf binds its arguments to one application request and calls its handler after parsing succeeds. The existing handlers coordinate transactions and return the results that the CLI prints.

`main.cpp` uses Boost.Ext.DI to construct the CLI and its handlers through their constructors. The configured transaction factory reads the CLI storage options when a handler first opens a transaction. The CSV and SQLite factories create their respective transaction implementations, each of which keeps its repositories in the same scope.

`TotalsExport` is a Facade for the rubric-wide query, CSV encoding, and file publication. The CLI supplies the destination. The stream-based encoder can also serve a download endpoint, which can run the same query and write the result to its own output stream.

## Calculation policies and Strategy

Each rubric owns two independent, inheritance-based strategies. `TotalCalculator` checks the assessment's rubric, handles an empty rubric, and calls the selected `FractionStrategy` followed by the selected `TotalScale`. Each fraction strategy reads criteria and evaluations through the rubric and assessment. It contains no switch over concrete algorithms. Policies are domain objects, not CLI options applied temporarily to a report: changing a rubric's policy changes subsequent totals and exports for everyone enrolled in that rubric.

| Strategy | Rule | Owned settings |
| --- | --- | --- |
| `WeightedAverageStrategy` | `sum(weight * score / criterion_max) / sum(weight)` | One finite positive weight per criterion ID |
| `EqualAverageStrategy` | `sum(score / criterion_max) / criterion_count` | None |
| `ContinuousPointsScale` | `maximum * fraction` | Finite positive maximum |
| `RoundedPointsScale` | Round `maximum * fraction` to an integer | Positive integer maximum; floor, ceil, or nearest rounding |
| `IntegerMarkScale` | `max(minimum, round(maximum * fraction))` | Integer minimum and maximum; rounding mode |

Nearest rounding uses half-up ties for nonnegative scores: `6.5` becomes `7`. Integer scales require integer bounds, and the minimum must be nonnegative and no greater than the maximum. Thus `--scale integer --max 10 --min 2 --rounding nearest` implements `max(2, round(10*f))`: half the work gives 5, and a student without evaluations receives 2. That minimum mark does not create any recorded evaluations.

A missing evaluation contributes zero to the fraction, including its weight in the denominator. A recorded zero remains a separate domain fact and still blocks deletion where required. An empty rubric always produces an unavailable total, even on a scale with a minimum mark. Weighted calculation divides weights by the largest weight, accumulates in `long double`, and forms the fraction before multiplying by the total maximum.

### Ownership and invariants

The three aggregate boundaries remain `Student`, `Rubric`, and `StudentAssessment`. `Criterion` retains its ID, name, and maximum: the maximum constrains evaluations regardless of the total algorithm. Weights now belong to `WeightedAverageStrategy` within `Rubric`; equal-average rubrics have no weights. The total maximum belongs to the total scale. Queries read `rubric.totalScale().maximum()`. A fixed scale can report a maximum without accepting one as a configuration parameter.

`Rubric` validates that a weighted policy covers exactly its criterion IDs. Adding or removing a criterion requires a complete resulting `FractionStrategy`; `Rubric` validates that strategy against the proposed criteria before installing either change. A failed operation preserves both. Criterion maxima are changed separately through `CriterionChangesService::changeMaximum`; weight configuration is handled by constructing a new `WeightedAverageStrategy`. The application can save both changes in one transaction. Neither `Criterion`, `Rubric`, nor `CriterionChangesService` accepts weights. `CriterionChangesService` rejects a criterion maximum below any recorded score and blocks deletion of criteria that have evaluations. Switching to equal average discards the old weights; switching back requires a complete new set. Changing calculation policies does not alter recorded evaluations or enrollments, and totals are recomputed from the current policy rather than retained as historical marks.

The public contracts are deliberately small:

```cpp
// FractionStrategy
Fraction calculate(const Rubric&, const StudentAssessment&) const;
void validateFor(std::span<const Criterion>) const;
std::unique_ptr<FractionStrategy> clone() const;

// TotalScale
Total apply(Fraction) const;
MaxTotalScore maximum() const;
std::unique_ptr<TotalScale> clone() const;
```

These are virtual operations. Configuration belongs only to concrete classes: `WeightedAverageStrategy::weights()`, `RoundedPointsScale::rounding()`, and `IntegerMarkScale::minimum()` / `rounding()`. Configured strategies expose no mutation operations. Input handling constructs complete replacements through concrete constructors.

`StrategyValue<T>` owns a non-null `unique_ptr<T>`, offers read-only access, and clones on copy. `RubricState` contains strategy values, so `getState()` is detached while preserving concrete types. Domain reconstruction clones these objects and validates compatibility; it does not decode type identifiers or depend on a list of supported algorithms. A custom strategy can therefore participate in domain calculation and snapshots without changing the aggregate.

`FractionStrategyCodec` and `TotalScaleCodec` live in infrastructure. They translate concrete strategy objects to storage records and back, using explicit type checks for encoding and persisted identifiers for decoding. Unsupported types fail explicitly. Adding a persistent strategy requires its codec and application configuration support, but no new operation on the strategy base interface or `Rubric`. The application retains convenient CLI commands by constructing replacements; no generic `withCriterion`, `withMaximum`, weight getter, or persistence method exists on the strategy bases.

The GoF **Strategy** pattern lets each rubric choose a fraction calculation and a total scale independently. The virtual interfaces give the domain service interchangeable algorithms. `Fraction` enforces a finite value in `[0, 1]`, and every scale returns a `Total` within its declared maximum. These contracts support substitutability. Keeping the two steps independent avoids a class for every formula and rounding combination. The existing Factory Method and export Facade address creation and export coordination respectively.

### CLI examples

The original commands retain their weighted-average / continuous-points defaults. Criterion `--weight` is required by the domain for weighted rubrics and rejected for equal-average rubrics. Omitting it is valid for equal average.

```bash
# Create a rubric that uses equal contributions and integer marks from 2 through 10.
./build/pos rubric add --name Mathematics --fraction equal \
    --scale integer --max 10 --min 2 --rounding nearest

# Replace only the fraction method of existing rubric 1; keep its total scale.
./build/pos rubric configure --rubric 1 --fraction equal

# Replace only its scale; keep the fraction method.
./build/pos rubric configure --rubric 1 --scale integer \
    --max 10 --min 2 --rounding nearest

# Return rubric 1 to weighted average (assuming it has exactly criteria 1 and 2).
./build/pos rubric configure --rubric 1 --fraction weighted \
    --weight 1:1 --weight 2:3

# Continuous points, or integer points rounded upwards.
./build/pos rubric configure --rubric 1 --scale continuous --max 30
./build/pos rubric configure --rubric 1 --scale rounded --max 30 --rounding ceil

./build/pos rubric list
./build/pos criterion list --rubric 1
```

`rubric configure` can replace both policies atomically. `--scale` requires `--max`; rounded and integer scales default to nearest rounding. `--min` is required only for the integer-mark scale and is rejected for other scales. Continuous scales reject rounding settings. `rubric set-max` keeps the current scale kind and rounding, validating the new bound against that scale's rules.

SQLite version-1 stores are migrated transactionally to version 2, preserving evaluations, criterion IDs, and allocation counters. Reads may use the migrated view without committing; the migration becomes durable with the first successful write. Legacy CSV snapshots without `policies.csv` load as weighted/continuous; new snapshots include policy settings. SQLite `NULL` and an empty CSV weight field represent an absent weight for equal average, not a zero weight.

The tests cover the original numerical regressions, equal averaging, rounding and minimum marks, invalid policy configurations, independent snapshots, and policy changes through both concrete adapters. CLI workflows include recalculation and CSV export across separate process launches; migration tests cover old stores and rollback of an unsuccessful migration/use case.
