with open('scheduler_extended.c', 'r') as f:
    content = f.read()

# Fix RR: add qcount, replace queue operations
# 1. Add qcount to declaration
content = content.replace(
    'int qhead = 0, qtail = 0;\n    int in_queue[MAX_PROCESS] = {0};\n    int index = 0;\n    \n    while (done < work_count) {\n        while (index < work_count && work[index].arrival_time <= current_time) {\n            if (!in_queue[index] && work[index].remaining_time > 0) {\n                queue[qtail++] = index;\n                in_queue[index] = 1;',
    'int qhead = 0, qtail = 0, qcount = 0;\n    int in_queue[MAX_PROCESS] = {0};\n    int index = 0;\n    \n    while (done < work_count) {\n        while (index < work_count && work[index].arrival_time <= current_time) {\n            if (!in_queue[index] && work[index].remaining_time > 0) {\n                queue[qtail] = index;\n                qtail = (qtail + 1) % MAX_PROCESS;\n                qcount++;\n                in_queue[index] = 1;'
)

# 2. Replace qhead == qtail with qcount == 0 (in RR context - two occurrences)
# The RR function has: if (qhead == qtail) { ...index < work_count... break... }
content = content.replace(
    'if (qhead == qtail) {\n            if (index < work_count)\n                current_time = work[index].arrival_time;\n            else\n                break;\n            continue;\n        }',
    'if (qcount == 0) {\n            if (index < work_count)\n                current_time = work[index].arrival_time;\n            else\n                break;\n            continue;\n        }'
)

# 3. Replace dequeue: queue[qhead++] -> circular
content = content.replace(
    'int idx = queue[qhead++];\n        in_queue[idx] = 0;',
    'int idx = queue[qhead];\n        qhead = (qhead + 1) % MAX_PROCESS;\n        qcount--;\n        in_queue[idx] = 0;'
)

# 4. Replace re-enqueue in else branch: queue[qtail++] = idx;
content = content.replace(
    'queue[qtail++] = idx;\n            in_queue[idx] = 1;\n        }\n    }\n    print_results("RR (时间片轮转)");',
    'queue[qtail] = idx;\n            qtail = (qtail + 1) % MAX_PROCESS;\n            qcount++;\n            in_queue[idx] = 1;\n        }\n    }\n    print_results("RR (时间片轮转)");'
)

# 5. Also fix the arrival enqueue in the else branch (inner while loop)
content = content.replace(
    'if (!in_queue[index] && work[index].remaining_time > 0) {\n                    queue[qtail++] = index;\n                    in_queue[index] = 1;\n                }\n                index++;\n            }\n            queue[qtail++] = idx;',
    'if (!in_queue[index] && work[index].remaining_time > 0) {\n                    queue[qtail] = index;\n                    qtail = (qtail + 1) % MAX_PROCESS;\n                    qcount++;\n                    in_queue[index] = 1;\n                }\n                index++;\n            }\n            queue[qtail] = idx;\n            qtail = (qtail + 1) % MAX_PROCESS;\n            qcount++;'
)

# Now fix MLFQ queues similarly
# MLFQ has: q[3][MAX_PROCESS], qhead[3], qtail[3], in_any_queue[MAX_PROCESS]
# Add qcount[3]
content = content.replace(
    'int qhead[3] = {0, 0, 0};\n    int qtail[3] = {0, 0, 0};\n    int in_any_queue[MAX_PROCESS] = {0};',
    'int qhead[3] = {0, 0, 0};\n    int qtail[3] = {0, 0, 0};\n    int qcount[3] = {0, 0, 0};\n    int in_any_queue[MAX_PROCESS] = {0};'
)

# MLFQ: qhead[lv] < qtail[lv] -> qcount[lv] > 0
content = content.replace(
    'if (qhead[lv] < qtail[lv]) {',
    'if (qcount[lv] > 0) {'
)

# MLFQ: q[lv][qhead[lv]++] -> circular
content = content.replace(
    'selected_idx = q[lv][qhead[lv]++];',
    'selected_idx = q[lv][qhead[lv]];\n                qhead[lv] = (qhead[lv] + 1) % MAX_PROCESS;\n                qcount[lv]--;'
)

# MLFQ: Q0 enqueue of new arrivals: q[0][qtail[0]++] = i;
content = content.replace(
    'q[0][qtail[0]++] = i;\n                    in_any_queue[i] = 1;',
    'q[0][qtail[0]] = i;\n                    qtail[0] = (qtail[0] + 1) % MAX_PROCESS;\n                    qcount[0]++;\n                    in_any_queue[i] = 1;'
)

# MLFQ: demotion enqueue: q[new_level][qtail[new_level]++] = selected_idx;
content = content.replace(
    'q[new_level][qtail[new_level]++] = selected_idx;\n            in_any_queue[selected_idx] = 1;',
    'q[new_level][qtail[new_level]] = selected_idx;\n            qtail[new_level] = (qtail[new_level] + 1) % MAX_PROCESS;\n            qcount[new_level]++;\n            in_any_queue[selected_idx] = 1;'
)

# MLFQ: stay in same queue: q[selected_queue][qtail[selected_queue]++] = selected_idx;
content = content.replace(
    'q[selected_queue][qtail[selected_queue]++] = selected_idx;\n            in_any_queue[selected_idx] = 1;\n        }\n        \n        /* 5.',
    'q[selected_queue][qtail[selected_queue]] = selected_idx;\n            qtail[selected_queue] = (qtail[selected_queue] + 1) % MAX_PROCESS;\n            qcount[selected_queue]++;\n            in_any_queue[selected_idx] = 1;\n        }\n        \n        /* 5.'
)

with open('scheduler_extended.c', 'w') as f:
    f.write(content)

print("Patches applied successfully")
