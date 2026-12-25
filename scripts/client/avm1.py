"""Runs the root code of a GFx movie outside the game, for the tests of gfx_patch.py: enough of ActionScript 2 (AVM1)
for the 1.69's menu films. A film is its named clips with the numbers the code reads; `sent` keeps each FSCommand and
`calls` each method of a clip that does nothing here. An action it does not know is an error, never skipped."""
from __future__ import annotations

import math
import struct

import gfx_patch as g


class Obj(dict):
    """An object, an array (keys '0', '1', ... and 'length') or a clip."""
    __hash__ = object.__hash__
    __eq__ = object.__eq__


class Function:
    def __init__(self, vm, params, code, scope, flags, registers, pool):
        self.vm, self.params, self.code, self.scope, self.flags, self.registers, self.pool = vm, params, code, scope, flags, registers, pool

    def __call__(self, this, *args):
        local, registers = Obj(), [None] * max(self.registers, 256)
        at = 1
        for flag, value in ((1, this), (4, None), (16, None), (64, self.vm.player), (128, None), (256, self.vm.globals)):
            if self.flags & flag:
                registers[at], at = value, at + 1
        for k, (register, name) in enumerate(self.params):
            value = args[k] if k < len(args) else None
            if register:
                registers[register] = value
            else:
                local[name] = value
        if not self.flags & 2:
            local['this'] = this
        return self.vm.run(self.code, self.scope + [local], registers, list(self.pool), this)


def key(value) -> str:
    return str(int(value)) if isinstance(value, (int, float)) and not isinstance(value, bool) and value == int(value) else str(value)


def text(value) -> str:
    return 'undefined' if value is None else key(value) if isinstance(value, (int, float)) else '_level0' if isinstance(value, Obj) else str(value)


def number(value) -> float:
    try:
        return float(value) if value is not None and not isinstance(value, Obj) else math.nan
    except ValueError:
        return math.nan


def array(values) -> Obj:
    out = Obj({str(k): v for k, v in enumerate(values)})
    out['length'] = len(values)
    return out


def items(value: Obj) -> list:
    return [value.get(str(k)) for k in range(int(value['length']))]


def refill(value: Obj, values: list) -> None:
    value.clear()
    value.update(array(values))


class Movie:
    def __init__(self, movie: bytes, given: dict | None = None):
        self.data, _, first = g._open(movie)
        self.top = list(g._tags(self.data, first, len(self.data)))
        self.defines, self.exports = g._defines(self.data, self.top), g._exports(self.data, self.top)
        self.sent, self.calls, self.depth = [], [], 1000
        # the game loads each film into a clip of BaseUI.swf: its root is not the player's
        self.root, self.player, self.globals = Obj(self.children(self.top)), Obj(), Obj()
        self.globals.update({'_global': self.globals, '_root': self.player, 'BaseUI': self.player, 'Math': Obj()})
        self.root.update({'this': self.root, '_name': 'film', '_xmouse': 0, '_ymouse': 0, '_xscale': 100, **(given or {})})
        for code, _, body, length in self.top:
            if code == g.DO_ACTION:
                self.run(self.data[body:body + length], [self.globals, self.root], [None] * 256, [], self.root)

    def children(self, tags) -> dict:
        out = {}
        for code, _, body, length in tags:
            if code == g.SHOW_FRAME:
                break
            if code == g.PLACE_OBJECT2 and self.data[body] & 32:
                place = g._place(self.data, body)
                character, name = place['character'], place['name']
                if name is None:  # with a colour or a ratio before it: the hit areas
                    name = 'hitBox'
                x, y = g._matrix_offset(place['matrix']) if place['matrix'] and place['matrix'][0] < 0x40 else (0.0, 0.0)
            elif code == g.PLACE_OBJECT3:
                end = g._matrix_end(self.data, body + 6)
                name = self.data[end:self.data.index(b'\0', end)].decode('latin-1')
                character, (x, y) = struct.unpack_from('<H', self.data, body + 4)[0], (0.0, 0.0)
            else:
                continue
            out[name] = self.clip(character, name, x, y)
        return out

    def clip(self, character: int, name: str, x: float, y: float) -> Obj:
        out = Obj({'_name': name, '_x': x, '_y': y, '_width': 45, '_height': 45, '_visible': True, 'character': character})
        code, body, length = self.defines[character]
        if code == g.SPRITE:
            out.update(self.children(g._tags(self.data, body + 4, body + length)))
        return out

    # what the film asks of the player
    def member(self, owner, name: str):
        return owner.get(name) if isinstance(owner, Obj) else len(owner) if isinstance(owner, str) and name == 'length' else None

    def method(self, owner, name: str, args: list):
        found = self.member(owner, name)
        if callable(found):
            return found(owner, *args)
        if isinstance(owner, str):
            if name == 'split':
                return array(owner.split(args[0]))
            return {'toUpperCase': owner.upper, 'toLowerCase': owner.lower, 'indexOf': lambda: owner.find(args[0])}[name]()
        if isinstance(owner, Obj) and 'length' in owner:
            values = items(owner)
            if name == 'push':
                refill(owner, values + args)
                return owner['length']
            if name == 'pop':
                last = values.pop() if values else None
                refill(owner, values)
                return last
            if name == 'splice':
                at, count = int(args[0]), int(args[1])
                cut, values[at:at + count] = values[at:at + count], args[2:]
                refill(owner, values)
                return array(cut)
        if name == 'getNextHighestDepth':
            self.depth += 1
            return self.depth
        if name == 'attachMovie':
            owner[args[1]] = self.clip(self.exports[args[0]], args[1], 0.0, 0.0)
            return owner[args[1]]
        if isinstance(owner, Obj):
            self.calls.append((owner.get('_name'), name, args))
        return None

    def lookup(self, scope: list, name: str):
        for level in reversed(scope):
            if name in level:
                return level[name]
        return None

    def assign(self, scope: list, name: str, value) -> None:
        name = name.rsplit('.', 1)[-1]
        next((level for level in reversed(scope) if name in level), self.root)[name] = value

    def operands(self, data: bytes, pool: list, registers: list) -> list:
        at, out = 0, []
        while at < len(data):
            kind, at = data[at], at + 1
            if kind == 0:
                end = data.index(b'\0', at)
                out.append(data[at:end].decode('utf-8', 'replace'))
                at = end + 1
            elif kind in (2, 3):
                out.append(None)
            elif kind == 4:
                out.append(registers[data[at]])
                at += 1
            elif kind == 5:
                out.append(bool(data[at]))
                at += 1
            elif kind == 6:
                out.append(struct.unpack('<d', data[at + 4:at + 8] + data[at:at + 4])[0])
                at += 8
            elif kind in (1, 7):
                out.append(struct.unpack_from('<f' if kind == 1 else '<i', data, at)[0])
                at += 4
            else:
                size = 1 if kind == 8 else 2
                out.append(pool[int.from_bytes(data[at:at + size], 'little')])
                at += size
        return out

    def run(self, code: bytes, scope: list, registers: list, pool: list, this):
        at, stack, steps = 0, [], 0

        def pop():
            return stack.pop() if stack else None

        def many() -> list:
            return [pop() for _ in range(int(pop() or 0))]
        while at < len(code):
            steps += 1
            if steps > 200000:
                raise RuntimeError('The film does not end.')
            op, at = code[at], at + 1
            if op == 0:
                break
            body = b''
            if op >= 0x80:
                size = struct.unpack_from('<H', code, at)[0]
                body, at = code[at + 2:at + 2 + size], at + 2 + size
            if op == 0x96:
                stack += self.operands(body, pool, registers)
            elif op == 0x88:
                pool[:] = [s.decode('utf-8', 'replace') for s in body[2:].split(b'\0')[:-1]]
            elif op == 0x17:
                pop()
            elif op == 0x87:
                registers[body[0]] = stack[-1]
            elif op == 0x1C:
                stack.append(self.lookup(scope, text(pop())))
            elif op in (0x1D, 0x3C):
                value, name = pop(), text(pop())
                self.assign(scope, name, value) if op == 0x1D else scope[-1].__setitem__(name, value)
            elif op == 0x41:
                scope[-1].setdefault(text(pop()), None)
            elif op == 0x4E:
                name, owner = pop(), pop()
                stack.append(self.member(owner, key(name)))
            elif op == 0x4F:
                value, name, owner = pop(), key(pop()), pop()
                if isinstance(owner, Obj):
                    owner[name] = value
                    if 'length' in owner and name.isdigit():
                        owner['length'] = max(owner['length'], int(name) + 1)
            elif op == 0x3A:
                name, owner = key(pop()), pop()
                stack.append(isinstance(owner, Obj) and owner.pop(name, None) is not None)
            elif op == 0x3D:
                name = text(pop())
                args, found = many(), self.lookup(scope, name)
                if not callable(found):
                    raise RuntimeError(f'The film calls {name}, which is not a function.')
                # called by name: `this` is the clip that has the function, whoever calls it
                stack.append(found(self.root if self.root.get(name) is found else this, *args))
            elif op == 0x52:
                name, owner = pop(), pop()
                stack.append(self.method(owner, text(name), many()))
            elif op in (0x40, 0x42):
                name = pop() if op == 0x40 else None
                args = many()
                stack.append(array(args) if name in (None, 'Array') else args[0] if args else Obj())
            elif op == 0x43:
                made = Obj()
                for _ in range(int(pop())):
                    value = pop()
                    made[key(pop())] = value
                stack.append(made)
            elif op == 0x12:
                stack.append(not pop())
            elif op in (0x47, 0x21):
                right, left = pop(), pop()
                plain = all(isinstance(v, (int, float)) for v in (left, right)) and op == 0x47
                stack.append(left + right if plain else text(left) + text(right))
            elif op in (0x0B, 0x0C, 0x0D):
                right, left = number(pop()), number(pop())
                stack.append(left - right if op == 0x0B else left * right if op == 0x0C else left / right if right else math.nan)
            elif op in (0x48, 0x67):
                right, left = number(pop()), number(pop())
                stack.append(left < right if op == 0x48 else left > right)
            elif op in (0x49, 0x66):
                right, left = pop(), pop()
                stack.append(left is right if isinstance(left, Obj) or isinstance(right, Obj) or left is None or right is None else left == right)
            elif op in (0x50, 0x51):
                stack.append(number(pop()) + (1 if op == 0x50 else -1))
            elif op == 0x4A:
                stack.append(number(pop()))
            elif op == 0x4C:
                stack.append(stack[-1])
            elif op == 0x3E:
                return pop()
            elif op in (0x26, 0x07):  # Trace, Stop
                pop() if op == 0x26 else None
            elif op in (0x99, 0x9D):
                if op == 0x99 or pop():
                    at += struct.unpack_from('<h', body)[0]
            elif op == 0x83:
                self.sent.append(tuple(s.decode('latin-1') for s in body.split(b'\0')[:2]))
            elif op == 0x9A:
                argument, target = pop(), pop()
                self.sent.append((text(target), text(argument)))
            elif op in (0x8E, 0x9B):
                end = body.index(b'\0')
                name, count, where = body[:end].decode(), struct.unpack_from('<H', body, end + 1)[0], end + 3
                registers_used, flags = (body[where], struct.unpack_from('<H', body, where + 1)[0]) if op == 0x8E else (4, 0)
                where += 3 if op == 0x8E else 0
                params = []
                for _ in range(count):
                    register, where = (body[where], where + 1) if op == 0x8E else (0, where)
                    end = body.index(b'\0', where)
                    params.append((register, body[where:end].decode()))
                    where = end + 1
                size = struct.unpack_from('<H', body, where)[0]
                made = Function(self, params, code[at:at + size], list(scope), flags, registers_used, pool)
                at += size
                scope[-1].__setitem__(name, made) if name else stack.append(made)
            else:
                raise RuntimeError(f'Action {op:#x} at {at - 1:#x}.')
        return None
