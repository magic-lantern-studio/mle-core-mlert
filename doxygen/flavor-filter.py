#!/usr/bin/env python3
"""Doxygen input filter: document all three flavors of a header at once.

The preprocessor lines of the flavor conditionals are blanked, so that Doxygen
sees every branch, and each declaration that only some flavors compile is
marked with \\runtimeonly, \\workprintonly or \\rehearsalonly. No lines are
added, so that line numbers still match the sources.
"""
import os
import re
import sys

FLAVORS = {
    'runtime': {'MLE_DIGITAL_PLAYPRINT'},
    'rehearsal': {'MLE_REHEARSAL', 'MLE_DIGITAL_WORKPRINT'},
    'inventor': {'MLE_DIGITAL_WORKPRINT'},
}
ALL = frozenset(FLAVORS)
MARKS = {
    frozenset(['runtime']): r'\runtimeonly',
    frozenset(['rehearsal', 'inventor']): r'\workprintonly',
    frozenset(['rehearsal']): r'\rehearsalonly',
}
# Headers that only one flavor installs.
INSTALLED = {'player.h': frozenset(['rehearsal'])}

DIRECTIVE = re.compile(r'\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)')
MACRO = r'(MLE_REHEARSAL|MLE_DIGITAL_WORKPRINT|MLE_DIGITAL_PLAYPRINT)'
CONTAINER = re.compile(r'(?:typedef\s+|template\s*<[^>]*>\s*)?(?:class|struct|union|enum|namespace)\b|'
                       r'extern\s*"C"')
# A doc comment that is not about the declaration after it.
STANDALONE = re.compile(r'[\\@](?:file|defgroup|addtogroup|mainpage)\b')
LABEL = re.compile(r'^(?:(?:public|protected|private)\s*:\s*)+')


def condition(directive, rest):
    """The flavors that compile the first branch, or None for a conditional
    that is not about flavors."""
    rest = re.sub(r'/\*.*?(\*/|$)|//.*', '', rest).strip()
    if not re.search(MACRO, rest):
        return None
    m = (re.fullmatch(MACRO, rest) if directive != 'if' else
         re.fullmatch(r'(!?)\s*defined\s*\(?\s*' + MACRO + r'\s*\)?', rest))
    if not m:
        sys.exit('flavor-filter: cannot evaluate "#%s %s"' % (directive, rest))
    macro = m.groups()[-1]
    negated = directive == 'ifndef' or (directive == 'if' and m.group(1) == '!')
    return frozenset(f for f, defined in FLAVORS.items() if (macro in defined) != negated)


def resolve(lines, installed):
    """Blank the flavor directives and return the flavors of each line."""
    flavors, stack = [], []     # stack: the set of a flavor branch, or None
    for n, line in enumerate(lines):
        m = DIRECTIVE.match(line)
        if m:
            directive, rest = m.groups()
            flavor = None
            if directive in ('if', 'ifdef', 'ifndef'):
                flavor = condition(directive, rest)
                stack.append(flavor)
            elif stack:
                flavor = stack[-1]
                if directive == 'endif':
                    stack.pop()
                elif flavor is not None:
                    stack[-1] = ALL - flavor
            if flavor is not None:
                lines[n] = ''
        current = installed
        for branch in stack:
            if branch is not None:
                current = current & branch
        flavors.append(current)
    return flavors


def declarations(lines):
    """Yield (key, line, comment) for each declaration: the text that names it,
    the line that it starts on, and the line that ends its doc comment."""
    scope = []          # names of the open classes and namespaces
    statement = []      # pieces of the declaration being read
    start = comment = None
    in_comment = is_doc = False
    body = 0            # braces of a function body or an initializer
    opened = 0          # the line that the current comment opens on
    n = 0
    while n < len(lines):
        line = lines[n]
        text = line.strip()
        if in_comment:
            if '*/' in text:
                in_comment = False
                if is_doc:
                    about = not STANDALONE.search('\n'.join(lines[opened:n + 1]))
                    comment = n if about else None
            n += 1
            continue
        if text.startswith('/*') and (text.endswith('*/') or '*/' not in text):
            is_doc = text.startswith(('/**', '/*!')) and not text.startswith(('/**<', '/***'))
            if '*/' not in text:
                in_comment, opened = True, n
            elif is_doc:
                comment = None if STANDALONE.search(text) else n
            n += 1
            continue
        if text.startswith('#'):
            end = n
            while lines[end].rstrip().endswith('\\') and end + 1 < len(lines):
                end += 1
            m = re.match(r'#\s*define\s+(?!_)\w', text)
            if m and not body:
                key = ' '.join(' '.join(l.rstrip().rstrip('\\') for l in lines[n:end + 1]).split())
                yield (tuple(scope), key), n, comment
                comment = None
            n = end + 1
            continue
        code = re.sub(r'"(?:\\.|[^"\\])*"', '""', text)
        code = re.sub(r'/\*.*?\*/|//.*', '', code)
        if '/*' in code:            # a comment that opens after code
            code = code[:code.index('/*')]
            in_comment, is_doc = True, False
        code = code.strip()
        if body:
            body += code.count('{') - code.count('}')
            n += 1
            continue
        code = LABEL.sub('', code)
        if code:
            if not statement:
                start = n
            statement.append(code)
        joined = ' '.join(statement)
        brace = joined.find('{')
        complete = joined.count('(') <= joined.count(')')
        if brace >= 0 and complete:
            head = joined[:brace].strip()
            if CONTAINER.match(head) and '(' not in head:
                names = [w for w in re.split(r'[^\w]+', head.split(':')[0]) if w
                         and not w.endswith('_API')]
                if not head.startswith('extern'):
                    yield (tuple(scope), ' '.join(head.split())), start, comment
                scope.append(names[-1] if names else '')
            else:
                yield (tuple(scope), ' '.join(head.split())), start, comment
                body = joined.count('{') - joined.count('}')
            statement, comment = [], None
        elif joined.startswith('}'):
            if scope:
                scope.pop()
            statement, comment = [], None
        elif joined.endswith(';') and complete:
            if not re.match(r'(?:friend|return)\b|class\s+\w+\s*;', joined):
                yield (tuple(scope), ' '.join(joined.split())), start, comment
            statement, comment = [], None
        n += 1


def named(key):
    """What Doxygen knows a declaration by: the name of a macro or a type, and
    otherwise the whole signature."""
    scope, text = key
    m = (re.match(r'#\s*define\s+(\w+)', text) or
         re.match(r'typedef\s[^()]*?(\w+)\s*;$', text))
    return (scope, m.group(1)) if m else key


def filter_header(lines, name):
    installed = INSTALLED.get(name, ALL)
    flavors = resolve(lines, installed)
    found = list(declarations(lines))
    declared = {}       # the flavors that declare each thing, in any branch
    variants = {}       # the different ways that a macro or a type is defined
    for key, start, _ in found:
        which = named(key)
        declared[which] = declared.get(which, frozenset()) | flavors[start]
        if which != key and flavors[start] != ALL:
            variants.setdefault(which, {}).setdefault(flavors[start], set()).add(key)
    # Doxygen merges the documentation of the definitions of a name, so one note
    # covers them all.
    differs = {which for which, by in variants.items()
               if len({frozenset(keys) for keys in by.values()}) > 1}
    for key, start, comment in found:
        which = named(key)
        mark = MARKS.get(declared[which])
        if which in differs:
            mark = r'\flavordefinitions'
            differs.remove(which)
        if not mark:
            continue
        if comment is not None:
            lines[comment] = re.sub(r'\*+/(?!.*\*/)', lambda m: mark + ' */', lines[comment])
        else:
            indent = lines[start][:len(lines[start]) - len(lines[start].lstrip())]
            lines[start] = '%s/** %s */ %s' % (indent, mark, lines[start].lstrip())
    return lines


if __name__ == '__main__':
    with open(sys.argv[1], encoding='latin-1', newline='') as source:
        content = source.read().replace('\r\n', '\n')
    result = filter_header(content.split('\n'), os.path.basename(sys.argv[1]))
    sys.stdout.buffer.write('\n'.join(result).encode('latin-1'))
