echo "=== 1. CHECKING ASSIGNMENTS (data/output vs data/expected) ==="
for file in ../data/output/*.csv; do
    filename=$(basename "$file")
    expected="../data/expected_output/$filename"
    if [ -f "$expected" ]; then
        if diff -w -B -q "$expected" "$file" > /dev/null; then
            echo "✅ MATCH: $filename perfectly matches expected!"
        else
            expected_total=$(grep "^#Total:" "$expected" | tr -d '\r ')
            actual_total=$(grep "^#Total:" "$file" | tr -d '\r ')

            if [ -n "$expected_total" ] && [ "$expected_total" == "$actual_total" ]; then
                total_num=$(echo "$actual_total" | cut -d':' -f2)
                echo "⚠️  PARTIAL: $filename has differences, but general solution is the same (Total Flow: $total_num)"
            else
                echo "❌ FAIL: $filename has actual differences! Expected $expected_total, but got $actual_total"
            fi
        fi
    else
        echo "❓ MISSING: Could not find expected file for $filename"
    fi
done