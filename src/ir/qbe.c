#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "qbe.h"
#include "ir.h"

#define MAX_IR_LINES 30000
#define MAX_IR_FUNCTIONS 64
#define MAX_IR_VARIABLES 2048
#define MAX_CALL_ARGUMENTS 6

typedef struct { char *text; } IRLine;
typedef struct { char name[256]; char return_type[16]; } IRFunction;
typedef struct { char name[320]; int slot; } IRVariable;

static FILE *qbe_out;
static IRVariable variables[MAX_IR_VARIABLES];
static int variable_count;
static int load_temp_id;
static int fall_label_id;
static int dead_label_id;
static int terminated;
static char call_arguments[MAX_CALL_ARGUMENTS][64];
static int call_argument_count;

static char *trim(char *s)
{
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
    return s;
}

static int starts_with(const char *s, const char *prefix)
{
    return strncmp(s, prefix, strlen(prefix)) == 0;
}

static int is_temp_name(const char *name)
{
    if (!name || name[0] != 't' || !isdigit((unsigned char)name[1])) return 0;
    for (size_t i = 1; name[i]; ++i)
        if (!isdigit((unsigned char)name[i])) return 0;
    return 1;
}

static int find_variable(const char *name)
{
    for (int i = variable_count - 1; i >= 0; --i)
        if (strcmp(variables[i].name, name) == 0) return variables[i].slot;
    return -1;
}

static int add_variable(const char *name)
{
    int existing = find_variable(name);
    if (existing >= 0) return existing;
    if (variable_count >= MAX_IR_VARIABLES) return -1;
    int slot = variable_count;
    snprintf(variables[variable_count].name, sizeof variables[variable_count].name, "%s", name);
    variables[variable_count].slot = slot;
    variable_count++;
    return slot;
}

static void ensure_open_block(void)
{
    if (terminated)
    {
        fprintf(qbe_out, "@__dead%d\n", dead_label_id++);
        terminated = 0;
    }
}

static void emit_label(const char *label)
{
    fprintf(qbe_out, "@%s\n", label);
    terminated = 0;
}

static int resolve_operand(const char *raw, char *result, size_t capacity)
{
    if (!raw || !*raw) { snprintf(result, capacity, "0"); return 1; }
    if (is_temp_name(raw)) { snprintf(result, capacity, "%%%s", raw); return 1; }

    char *end = NULL;
    (void)strtol(raw, &end, 10);
    if (end && *end == '\0') { snprintf(result, capacity, "%s", raw); return 1; }

    int slot = find_variable(raw);
    if (slot < 0) return 0;
    ensure_open_block();
    int t = load_temp_id++;
    fprintf(qbe_out, "    %%load%d =w loadw %%slot%d\n", t, slot);
    snprintf(result, capacity, "%%load%d", t);
    return 1;
}

static int function_returns_int(const IRFunction *functions, int count, const char *name)
{
    for (int i = 0; i < count; ++i)
        if (strcmp(functions[i].name, name) == 0)
            return strcmp(functions[i].return_type, "int") == 0;
    return 1;
}

static int emit_call(const char *lhs, const char *rhs,
                     const IRFunction *functions, int function_count)
{
    char function_name[256] = {0};
    int argc = 0;
    if (sscanf(rhs, "call %255[^,], %d", function_name, &argc) != 2 ||
        argc < 0 || argc > MAX_CALL_ARGUMENTS || argc > call_argument_count)
        return 0;
    char *name = trim(function_name);
    int first = call_argument_count - argc;
    int returns_int = function_returns_int(functions, function_count, name);
    if (returns_int && !is_temp_name(lhs)) return 0;

    if (returns_int) fprintf(qbe_out, "    %%%s =w call $%s(", lhs, name);
    else fprintf(qbe_out, "    call $%s(", name);
    for (int i = 0; i < argc; ++i)
        fprintf(qbe_out, "%sw %s", i ? ", " : "", call_arguments[first + i]);
    fprintf(qbe_out, ")\n");
    call_argument_count = first;
    return 1;
}

static int emit_assignment(char *line, const IRFunction *functions, int function_count)
{
    char *equal = strstr(line, " = ");
    if (!equal) return 0;
    *equal = '\0';
    char *lhs = trim(line);
    char *rhs = trim(equal + 3);
    if (starts_with(rhs, "call ")) return emit_call(lhs, rhs, functions, function_count);

    ensure_open_block();
    if (rhs[0] == '-' || rhs[0] == '!' || rhs[0] == '+')
    {
        char value[64];
        const char *raw = trim(rhs + 1);
        if (!resolve_operand(raw, value, sizeof value)) return 0;
        if (!is_temp_name(lhs)) return 0;
        if (rhs[0] == '-') fprintf(qbe_out, "    %%%s =w sub 0, %s\n", lhs, value);
        else if (rhs[0] == '!') fprintf(qbe_out, "    %%%s =w ceqw %s, 0\n", lhs, value);
        else fprintf(qbe_out, "    %%%s =w copy %s\n", lhs, value);
        return 1;
    }

    char a[320] = {0}, op[32] = {0}, b[320] = {0};
    int count = sscanf(rhs, "%319s %31s %319s", a, op, b);
    if (count == 3)
    {
        char av[64], bv[64];
        if (!is_temp_name(lhs) || !resolve_operand(a, av, sizeof av) ||
            !resolve_operand(b, bv, sizeof bv)) return 0;
        const char *qbe_op = NULL;
        if (!strcmp(op, "+")) qbe_op = "add";
        else if (!strcmp(op, "-")) qbe_op = "sub";
        else if (!strcmp(op, "*")) qbe_op = "mul";
        else if (!strcmp(op, "/")) qbe_op = "div";
        else if (!strcmp(op, "%")) qbe_op = "rem";
        else if (!strcmp(op, "==")) qbe_op = "ceqw";
        else if (!strcmp(op, "!=")) qbe_op = "cnew";
        else if (!strcmp(op, "<")) qbe_op = "csltw";
        else if (!strcmp(op, "<=")) qbe_op = "cslew";
        else if (!strcmp(op, ">")) qbe_op = "csgtw";
        else if (!strcmp(op, ">=")) qbe_op = "csgew";
        if (!qbe_op) return 0;
        fprintf(qbe_out, "    %%%s =w %s %s, %s\n", lhs, qbe_op, av, bv);
        return 1;
    }

    if (count != 1) return 0;
    char value[64];
    if (!resolve_operand(a, value, sizeof value)) return 0;
    if (is_temp_name(lhs)) fprintf(qbe_out, "    %%%s =w copy %s\n", lhs, value);
    else {
        int slot = find_variable(lhs);
        if (slot < 0) return 0;
        fprintf(qbe_out, "    storew %s, %%slot%d\n", value, slot);
    }
    return 1;
}

static int emit_body_line(char *line, const IRFunction *functions, int function_count)
{
    line = trim(line);
    if (!*line || starts_with(line, "==========")) return 1;
    if (starts_with(line, "var ")) return 1;
    if (starts_with(line, "param "))
    {
        if (strstr(line, " -> ")) return 1; /* Function parameter declaration. */
        ensure_open_block();
        char *value = trim(line + 6);
        char resolved[64];
        if (!resolve_operand(value, resolved, sizeof resolved)) return 0;
        if (call_argument_count >= MAX_CALL_ARGUMENTS) return 0;
        snprintf(call_arguments[call_argument_count++], sizeof call_arguments[0], "%s", resolved);
        return 1;
    }
    if (starts_with(line, "ifFalse "))
    {
        char value[320], target[64], resolved[64];
        if (sscanf(line + 8, "%319s goto %63s", value, target) != 2) return 0;
        ensure_open_block();
        if (!resolve_operand(value, resolved, sizeof resolved)) return 0;
        int fall = fall_label_id++;
        fprintf(qbe_out, "    jnz %s, @__fall%d, @%s\n", resolved, fall, target);
        terminated = 1;
        char fall_name[32]; snprintf(fall_name, sizeof fall_name, "__fall%d", fall);
        emit_label(fall_name);
        return 1;
    }
    if (starts_with(line, "goto "))
    {
        ensure_open_block();
        fprintf(qbe_out, "    jmp @%s\n", trim(line + 5));
        terminated = 1;
        return 1;
    }
    if (line[strlen(line) - 1] == ':')
    {
        line[strlen(line) - 1] = '\0';
        emit_label(trim(line));
        return 1;
    }
    if (starts_with(line, "return"))
    {
        ensure_open_block();
        char *value = trim(line + 6);
        if (!*value) fprintf(qbe_out, "    ret\n");
        else {
            char resolved[64];
            if (!resolve_operand(value, resolved, sizeof resolved)) return 0;
            fprintf(qbe_out, "    ret %s\n", resolved);
        }
        terminated = 1;
        return 1;
    }
    if (strstr(line, " = ")) return emit_assignment(line, functions, function_count);
    return 0;
}

static int parse_function_header(const char *line, char *return_type, size_t rt_cap,
                                 char *name, size_t name_cap)
{
    return sscanf(line, "function %15s %255s", return_type, name) == 2 &&
           strlen(return_type) < rt_cap && strlen(name) < name_cap;
}

static int lower_function(IRLine *lines, int start, int end,
                          const IRFunction *functions, int function_count)
{
    char return_type[16], function_name[256];
    if (!parse_function_header(lines[start].text, return_type, sizeof return_type,
                               function_name, sizeof function_name)) return 0;

    variable_count = 0;
    load_temp_id = fall_label_id = dead_label_id = 0;
    call_argument_count = 0;
    terminated = 0;
    char parameter_names[MAX_CALL_ARGUMENTS][320];
    int parameter_count = 0;

    for (int i = start + 1; i < end; ++i)
    {
        char copy[2048]; snprintf(copy, sizeof copy, "%s", lines[i].text);
        char *line = trim(copy);
        if (starts_with(line, "param ") && strstr(line, " -> "))
        {
            char source_name[320], ir_name[320];
            if (sscanf(line, "param %319s -> %319s", source_name, ir_name) != 2 ||
                parameter_count >= MAX_CALL_ARGUMENTS) return 0;
            int slot = add_variable(ir_name);
            if (slot < 0) return 0;
            snprintf(parameter_names[parameter_count++], sizeof parameter_names[0], "%s", ir_name);
        }
        else if (starts_with(line, "var "))
        {
            int slot = add_variable(trim(line + 4));
            if (slot < 0) return 0;
        }
    }

    fprintf(qbe_out, "export function %s $%s(",
            strcmp(return_type, "int") == 0 ? "w" : "", function_name);
    for (int i = 0; i < parameter_count; ++i)
        fprintf(qbe_out, "%sw %%arg%d", i ? ", " : "", i);
    fprintf(qbe_out, ") {\n@start\n");

    for (int i = 0; i < variable_count; ++i)
        fprintf(qbe_out, "    %%slot%d =l alloc4 4\n", i);
    for (int i = 0; i < parameter_count; ++i)
    {
        int slot = find_variable(parameter_names[i]);
        fprintf(qbe_out, "    storew %%arg%d, %%slot%d\n", i, slot);
    }

    for (int i = start + 1; i < end; ++i)
    {
        char copy[2048]; snprintf(copy, sizeof copy, "%s", lines[i].text);
        char *line = trim(copy);
        if (!*line || starts_with(line, "var ") ||
            (starts_with(line, "param ") && strstr(line, " -> ")))
            continue;
        if (!emit_body_line(line, functions, function_count))
        {
            fprintf(stderr, "QBE lowering error in function %s: %s\n", function_name, line);
            return 0;
        }
    }

    if (call_argument_count != 0)
    {
        fprintf(stderr, "QBE lowering error: dangling call arguments in %s\n", function_name);
        return 0;
    }
    if (!terminated)
        fprintf(qbe_out, "    %s\n", strcmp(return_type, "int") == 0 ? "ret 0" : "ret");
    fprintf(qbe_out, "}\n\n");
    return !ferror(qbe_out);
}

static int lower_ir(FILE *ir_input, FILE *out)
{
    IRLine *lines = NULL;
    int line_count = 0, line_capacity = 0;
    char *buffer = NULL;
    size_t buffer_capacity = 0;
    ssize_t length;
    while ((length = getline(&buffer, &buffer_capacity, ir_input)) >= 0)
    {
        if (line_count >= MAX_IR_LINES) { free(buffer); return 0; }
        if (line_count == line_capacity)
        {
            int next = line_capacity ? line_capacity * 2 : 256;
            IRLine *grown = realloc(lines, (size_t)next * sizeof(*lines));
            if (!grown) { free(buffer); return 0; }
            lines = grown; line_capacity = next;
        }
        while (length > 0 && (buffer[length - 1] == '\n' || buffer[length - 1] == '\r'))
            buffer[--length] = '\0';
        lines[line_count++].text = strdup(buffer);
    }
    free(buffer);
    if (ferror(ir_input)) { for (int i=0;i<line_count;i++) free(lines[i].text); free(lines); return 0; }

    IRFunction functions[MAX_IR_FUNCTIONS];
    int function_count = 0;
    for (int i = 0; i < line_count; ++i)
    {
        char rt[16], name[256];
        if (starts_with(trim(lines[i].text), "function "))
        {
            if (function_count >= MAX_IR_FUNCTIONS ||
                !parse_function_header(trim(lines[i].text), rt, sizeof rt, name, sizeof name))
            { for (int j=0;j<line_count;j++) free(lines[j].text); free(lines); return 0; }
            snprintf(functions[function_count].name, sizeof functions[function_count].name, "%s", name);
            snprintf(functions[function_count].return_type, sizeof functions[function_count].return_type, "%s", rt);
            function_count++;
        }
    }

    qbe_out = out;
    int ok = 1;
    for (int i = 0; i < line_count && ok; ++i)
    {
        char copy[2048]; snprintf(copy, sizeof copy, "%s", lines[i].text);
        char *line = trim(copy);
        if (!starts_with(line, "function ")) continue;
        int end = i + 1;
        while (end < line_count && !starts_with(trim(lines[end].text), "end ")) end++;
        if (end >= line_count) { ok = 0; break; }
        ok = lower_function(lines, i, end, functions, function_count);
        i = end;
    }

    for (int i = 0; i < line_count; ++i) free(lines[i].text);
    free(lines);
    return ok && !ferror(out);
}

int qbe_generate(ASTNode *root, FILE *out)
{
    if (!root || !out) return 0;
    FILE *student_ir = tmpfile();
    if (!student_ir) return 0;
    int generated = ir_generate_to_file(root, student_ir);
    if (!generated || fflush(student_ir) != 0 || fseek(student_ir, 0, SEEK_SET) != 0)
    {
        fclose(student_ir);
        return 0;
    }
    int lowered = lower_ir(student_ir, out);
    fclose(student_ir);
    return lowered;
}
