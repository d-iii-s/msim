
fail() {
    {
        echo ""
        if (( $# > 0 )); then
            echo "$@"
        else
            cat -
        fi
    } >&2
    return 1
}

msim_tests_setup() {
    MSIM="$( dirname "$BATS_TEST_FILENAME" )/../../msim"
    # If we are running a prehistoric version of BATS, we need to setup
    # the temporary directory ourselves to be on the safe side.
    if [ "$( ( echo "$BATS_VERSION"; echo 1.3.0 ) | sort -V | head -n 1 || true )" = "1.3.0" ]; then
        MSIM_TEST_TMPDIR="$BATS_TEST_TMPDIR"
    else
        MSIM_TEST_TMPDIR="$( mktemp -d -p "$BATS_RUN_TMPDIR" )"
    fi
}

setup() {
    msim_tests_setup
}

deindent() {
    python3 -c 'import sys,textwrap; print(textwrap.dedent(sys.stdin.read()).strip())'
}

time_ms() {
    # The 'date' command does not print milliseconds correctly on all systems (such as Ubuntu 26.04).
    python3 -c 'import time; print(time.monotonic_ns() // 1000000)'
}

show_string_diff() {
    echo "-- Difference (- expected, + actual)"
    diff -ud <( printf '%s\n' "$1" ) <( printf '%s\n' "$2" )
}

msim_command_check() {
    local expected="$( echo "$expected" | deindent )"
    local expected_exit_code_is_zero="${exit_success:-true}"
    local expected_exit_code="${expected_exit_code:-}"
    echo "$config" | deindent >"$MSIM_TEST_TMPDIR/msim.conf"
    echo "quit" >>"$MSIM_TEST_TMPDIR/msim.conf"

    {
        echo
        echo "# MSIM configuration msim.conf"
        sed 's:.*:#  | &:' "$MSIM_TEST_TMPDIR/msim.conf"
    } >&2

    run bash -c "cd '$MSIM_TEST_TMPDIR' && '$MSIM'"
    {
        echo
        echo "# MSIM output (stdout and stderr interleaved)"
        echo "$output" | sed 's:.*:#  | &:'
    } >&2

    if $expected_exit_code_is_zero; then
        if [ "$status" -ne 0 ]; then
            fail "MSIM failed with exit code $status."
        fi
    else
        if [ "$status" -eq 0 ]; then
            fail "MSIM terminated with exit code 0 but expecting failure."
        fi
        if [ "$status" -eq 139 ]; then
            fail "MSIM terminated with exit code 139 SIGSEGV."
        fi
    fi

    if [ "$output" != "$expected" ]; then
        {
            echo "Failure: unexpected output."
            echo "-- Expected --"
            echo "$expected"
            echo "-- Actual --"
            echo "$output"
            show_string_diff "$expected" "$output"
            echo "--"
        } | fail
    fi
}

msim_run_sys() {
    local test_dir="$( dirname "$BATS_TEST_FILENAME" )/$1"
    shift
    local expected_from_simulator="$( cat "$test_dir/${expected:-host.expected}" )"

    local expected_exit_code_is_zero="${exit_success:-true}"

    cat "$test_dir/msim.conf" >"$MSIM_TEST_TMPDIR/msim.conf"

    {
        echo
        echo "# MSIM configuration msim.conf"
        sed 's:.*:#  | &:' "$MSIM_TEST_TMPDIR/msim.conf"
    } >&2

    run bash -c "cd '$MSIM_TEST_TMPDIR' && '$MSIM'"
    {
        echo
        echo "# MSIM output (stdout and stderr interleaved)"
        echo "$output" | sed 's:.*:#  | &:'
    } >&2

    if $expected_exit_code_is_zero; then
        if [ "$status" -ne 0 ]; then
            fail "MSIM failed with exit code $status."
        fi
    else
        if [ "$status" -eq 0 ]; then
            fail "MSIM terminated with exit code 0 but expecting failure."
        fi
        if [ "$status" -eq 139 ]; then
            fail "MSIM terminated with exit code 139 SIGSEGV."
        fi
    fi

    if [ "$output" != "$expected_from_simulator" ]; then
        {
            echo "Failure: unexpected output."
            echo "-- Expected --"
            echo "$expected_from_simulator"
            echo "-- Actual --"
            echo "$output"
            show_string_diff "$expected_from_simulator" "$output"
            echo "--"
        } | fail
    fi
}


msim_run_code() {
    local test_dir="$( dirname "$BATS_TEST_FILENAME" )/$1"
    shift
    local expected_from_guest="$( cat "$test_dir/guest.expected" )"
    local expected_from_simulator="$( cat "$test_dir/${expected:-host.expected}" )"

    echo "quit" >>"$MSIM_TEST_TMPDIR/msim.conf"
    (
        sed -e 's#"\([A-Za-z0-9_.-]\+[.]bin\)"#"'"$test_dir"'/\1"#g' <"$test_dir/msim.conf"
        if grep -q printer "$test_dir/msim.conf"; then
            echo "printer redir \"$MSIM_TEST_TMPDIR/printer.output\""
        fi
    ) >"$MSIM_TEST_TMPDIR/msim.conf"

    {
        echo
        echo "# MSIM configuration msim.conf"
        sed 's:.*:#  | &:' "$MSIM_TEST_TMPDIR/msim.conf"
    } >&2

    local commands="/dev/null"
    if [ -f "$test_dir/msim.commands" ]; then
        # MSIM prints the executed commands, so using absolute paths to the
        # images would make the output depend on the location of the sources.
        cp "$test_dir"/*.bin "$MSIM_TEST_TMPDIR/"
        commands="$test_dir/msim.commands"
    fi

    local start_ms=""
    if [ -n "${min_time_ms:-}" ]; then
        start_ms="$( time_ms )"
    fi

    run bash -c "cd '$MSIM_TEST_TMPDIR' && '$MSIM' $* <'$commands'"

    local elapsed_ms=""
    if [ -n "${min_time_ms:-}" ]; then
        elapsed_ms="$(( $( time_ms ) - start_ms ))"
    fi

    {
        echo
        echo "# MSIM output (stdout and stderr interleaved)"
        echo "$output" | sed 's:.*:#  | &:'
    } >&2

    if [ "$status" -ne 0 ]; then
        fail "MSIM failed with exit code $status."
    fi

    if [ -n "${min_time_ms:-}" ] && [ "$elapsed_ms" -lt "$min_time_ms" ]; then
        fail "MSIM took only $elapsed_ms ms, expected at least $min_time_ms ms."
    fi

    output="$( echo "$output" | sed 's#^\[msim\] $#[msim]#' )"

    if [ "$output" != "$expected_from_simulator" ]; then
        {
            echo "Failure: unexpected simulator output."
            echo "-- Expected --"
            echo "$expected_from_simulator"
            echo "-- Actual --"
            echo "$output"
            show_string_diff "$expected_from_simulator" "$output"
            echo "--"
        } | fail
    fi

    local guest_output="$( cat "$MSIM_TEST_TMPDIR/printer.output" )"

    if [ "$guest_output" != "$expected_from_guest" ]; then
        {
            echo "Failure: unexpected guest output."
            echo "-- Expected --"
            echo "$expected_from_guest"
            echo "-- Actual --"
            echo "$guest_output"
            show_string_diff "$expected_from_guest" "$guest_output"
            echo "--"
        } | fail
    fi
}
