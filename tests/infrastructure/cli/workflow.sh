#!/usr/bin/env bash
set -euo pipefail

pos=("$1")
test_directory=$(mktemp -d)
trap 'rm -rf -- "$test_directory"' EXIT
cd "$test_directory"

if [[ $2 == csv ]]; then
    pos+=(--csv-dir 'csv store')
fi

expect() {
    local expected_exit=$1 expected_text=$2
    shift 2
    local output actual_exit=0
    output=$("${pos[@]}" "$@" 2>stderr) || actual_exit=$?
    local errors
    errors=$(cat stderr)

    if [[ $actual_exit != "$expected_exit" ]] ||
       { [[ $actual_exit == 0 ]] && [[ $output != *"$expected_text"* || -n $errors ]]; } ||
       { [[ $actual_exit != 0 ]] && [[ $errors != *"$expected_text"* || -n $output ]]; }; then
        printf 'Command failed expectation: %s\nExpected status %s and text %s\nGot status %s\nstdout: %s\nstderr: %s\n' \
            "$*" "$expected_exit" "$expected_text" "$actual_exit" "$output" "$errors" >&2
        exit 1
    fi
}

expect 0 'Manage students' --help
expect 0 'Manage evaluations for enrolled students' --help
expect 0 'Record an evaluation for a criterion' evaluation record --help
expect 0 'Student name' student add --help
expect 2 '--name' student add
expect 2 'unexpected' student add --name 'Parsed but not executed' --unexpected
expect 2 'list' student add --name 'Parsed but not executed' list
expect 2 'unsigned decimal ID' student remove --student -1
expect 2 'unsigned decimal ID' student remove --student 18446744073709551616
if [[ $2 == sqlite ]]; then
    expect 2 '--csv-dir' --db other.sqlite3 --csv-dir 'csv store' student list
fi
[[ ! -e db.sqlite3 && ! -e other.sqlite3 && ! -e 'csv store' ]]

expect 0 'Added student 1' student add --name 'Ada, "Ace"'
expect 0 'Added student 2' student add --name Grace
expect 0 'Grace' student list
expect 0 'Added rubric 1' rubric add --name Algorithms --max 30
expect 0 'Enrolled student 1' enrollment add --student 1 --rubric 1
expect 0 'Enrolled student 2' enrollment add --student 2 --rubric 1
expect 0 'Unavailable (no criteria)' total show --student 1 --rubric 1
expect 0 'Exported 2' total export --rubric 1 --output unavailable.csv
[[ $(cat unavailable.csv) == *'1,"Ada, ""Ace""",1,Algorithms,,'* ]]

expect 0 'Added criterion 1' criterion add --rubric 1 --name Homework --max 10 --weight 1
expect 0 'Added criterion 2' criterion add --rubric 1 --name Exam --max 20 --weight 3
expect 0 'weight 3' criterion list --rubric 1
expect 0 '0 / 30' total list --rubric 1
expect 0 'Evaluation recorded' evaluation record --student 1 --rubric 1 --criterion 1 --score 0
expect 0 '0 / 10' evaluation list --student 1 --rubric 1
expect 0 'No evaluation (max 20)' evaluation list --student 1 --rubric 1
expect 0 'Evaluation corrected' evaluation correct --student 1 --rubric 1 --criterion 1 --score 8
expect 1 'score' evaluation correct --student 1 --rubric 1 --criterion 1 --score 11
expect 2 'representable' evaluation correct --student 1 --rubric 1 --criterion 1 --score -1e-500
expect 0 '8 / 10' evaluation list --student 1 --rubric 1
expect 0 '6 / 30' total show --student 1 --rubric 1

expect 0 'Exported 2' total export --rubric 1 --output 'course totals.csv'
expected_csv=$'student_id,student_name,rubric_id,rubric_name,total_score,max_total_score\r\n1,"Ada, ""Ace""",1,Algorithms,6,30\r\n2,Grace,1,Algorithms,0,30\r\n'
cmp 'course totals.csv' <(printf '%s' "$expected_csv")
expect 1 'course totals.csv' total export --rubric 1 --output 'course totals.csv'
cmp 'course totals.csv' <(printf '%s' "$expected_csv")
expect 1 'Rubric not found' total export --rubric 99 --output missing.csv
[[ ! -e missing.csv ]]

expect 0 'Evaluation canceled' evaluation cancel --student 1 --rubric 1 --criterion 1
expect 0 '0 / 30' total show --student 1 --rubric 1
expect 0 'Renamed student 1' student rename --student 1 --name Ada
expect 0 'Renamed rubric 1' rubric rename --rubric 1 --name Programming
expect 0 'Updated maximum' rubric set-max --rubric 1 --max 40
expect 0 'max 40' rubric list
expect 0 'Renamed criterion 1' criterion rename --rubric 1 --criterion 1 --name Project
expect 0 'Updated settings' criterion configure --rubric 1 --criterion 1 --max 15 --weight 2
expect 0 'weight 2' criterion list --rubric 1
expect 0 'Removed criterion 1' criterion remove --rubric 1 --criterion 1
expect 0 'Unenrolled student 1' enrollment remove --student 1 --rubric 1
expect 0 'Removed rubric 1' rubric remove --rubric 1
expect 0 'Removed student 1' student remove --student 1

if [[ $2 == sqlite ]]; then
    [[ -f db.sqlite3 ]]
    expect 0 'No students' --db other.sqlite3 student list
elif [[ $2 == csv ]]; then
    [[ -f 'csv store/CURRENT' && ! -e db.sqlite3 ]]
fi

# Calculation policies persist across separate process launches.
expect 0 'Added rubric 2' rubric add --name Marks --max 10 --fraction equal --scale integer --min 2 --rounding nearest
expect 0 'Enrolled student 2' enrollment add --student 2 --rubric 2
expect 0 'Unavailable (no criteria)' total show --student 2 --rubric 2
expect 1 'no criterion weights' criterion add --rubric 2 --name Invalid --max 10 --weight 1
expect 0 'Added criterion 1' criterion add --rubric 2 --name Homework --max 10
expect 0 'Added criterion 2' criterion add --rubric 2 --name Exam --max 100
expect 0 '2 / 10' total show --student 2 --rubric 2
expect 0 'Evaluation recorded' evaluation record --student 2 --rubric 2 --criterion 1 --score 5
expect 0 'Evaluation recorded' evaluation record --student 2 --rubric 2 --criterion 2 --score 80
expect 0 '7 / 10' total show --student 2 --rubric 2
expect 0 'Updated calculation' rubric configure --rubric 2 --scale rounded --max 10 --rounding floor
expect 0 '6 / 10' total show --student 2 --rubric 2
expect 1 'exactly one weight' rubric configure --rubric 2 --fraction weighted --weight 1:1
expect 0 '6 / 10' total show --student 2 --rubric 2
expect 0 'Updated calculation' rubric configure --rubric 2 --fraction weighted --weight 1:1 --weight 2:3
expect 0 '7 / 10' total show --student 2 --rubric 2
expect 0 'Updated calculation' rubric configure --rubric 2 --scale rounded --max 10 --rounding ceil
expect 0 '8 / 10' total show --student 2 --rubric 2
expect 0 'Exported 1' total export --rubric 2 --output marks.csv
[[ $(cat marks.csv) == *'2,Grace,2,Marks,8,10'* ]]
expect 0 'Updated calculation' rubric configure --rubric 2 --fraction equal --scale continuous --max 100
expect 0 '65 / 100' total show --student 2 --rubric 2
expect 0 'n/a (equal average)' criterion list --rubric 2
expect 1 'Invalid total scale configuration' rubric configure --rubric 2 --scale continuous --max 100 --rounding floor
expect 1 'Integer scales require integer bounds' rubric configure --rubric 2 --scale rounded --max 9.5
expect 1 'Duplicate criterion weight' rubric configure --rubric 2 --fraction weighted --weight 1:1 --weight 1:2
expect 1 'requires --max' rubric configure --rubric 2 --scale integer --min 2
expect 0 '65 / 100' total show --student 2 --rubric 2
