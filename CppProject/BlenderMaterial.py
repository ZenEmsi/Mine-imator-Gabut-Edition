"""Turns materials into one texture each by following what they show as colour.

Imported by BlenderRig.py inside Blender. Lights and everything that depends on
the view are left out. Node setups that are not understood use their first image.
"""
import bpy
import colorsys
import numpy as np

SIZE = 256  # Textures of materials that only depend on the texture coordinate


def linear(values):
    return np.where(values <= .04045, values / 12.92, ((np.maximum(values, 0) + .055) / 1.055) ** 2.4)


def encoded(values):
    values = np.clip(values, 0, 1)
    return np.where(values <= .0031308, values * 12.92, 1.055 * values ** (1 / 2.4) - .055)


def pixels(image):
    """Linear colour and opacity of an image as rows from the bottom up."""
    width, height = image.size
    data = np.empty(width * height * image.channels, np.float32)
    image.pixels.foreach_get(data)
    data = data.reshape(height, width, -1)
    color = data[:, :, :3] if data.shape[2] >= 3 else np.repeat(data[:, :, :1], 3, axis=2)
    alpha = data[:, :, 3] if data.shape[2] == 4 else np.ones((height, width), np.float32)
    if not image.is_float and image.colorspace_settings.name == "sRGB":
        color = linear(color)
    return color, alpha


def vector(value):
    value = np.asarray(value, np.float32)
    return np.repeat(value[..., None], 3, axis=-1) if value.ndim in (0, 2) else value[..., :3]


def number(value):
    value = np.asarray(value, np.float32)
    return value if value.ndim in (0, 2) else value[..., 0] * .2126 + value[..., 1] * .7152 + value[..., 2] * .0722


BLENDS = dict(
    MIX=lambda a, b: b, ADD=lambda a, b: a + b, SUBTRACT=lambda a, b: a - b, MULTIPLY=lambda a, b: a * b,
    DARKEN=np.minimum, LIGHTEN=np.maximum, DIFFERENCE=lambda a, b: np.abs(a - b), SCREEN=lambda a, b: 1 - (1 - a) * (1 - b),
    DIVIDE=lambda a, b: np.where(b == 0, 0, a / np.where(b == 0, 1, b)), EXCLUSION=lambda a, b: a + b - 2 * a * b,
    OVERLAY=lambda a, b: np.where(a < .5, 2 * a * b, 1 - 2 * (1 - a) * (1 - b)),
    SOFT_LIGHT=lambda a, b: (1 - a) * a * b + a * (1 - (1 - a) * (1 - b)),
    LINEAR_LIGHT=lambda a, b: a + 2 * b - 1, DODGE=lambda a, b: np.where(b >= 1, 1, np.minimum(a / np.where(b >= 1, 1, 1 - b), 1)),
    BURN=lambda a, b: np.where(b <= 0, 0, np.maximum(1 - (1 - a) / np.where(b <= 0, 1, b), 0)))
MATHS = dict(
    ADD=lambda a, b, c: a + b, SUBTRACT=lambda a, b, c: a - b, MULTIPLY=lambda a, b, c: a * b,
    DIVIDE=lambda a, b, c: np.where(b == 0, 0, a / np.where(b == 0, 1, b)), MULTIPLY_ADD=lambda a, b, c: a * b + c,
    POWER=lambda a, b, c: np.abs(a) ** b, MINIMUM=lambda a, b, c: np.minimum(a, b), MAXIMUM=lambda a, b, c: np.maximum(a, b),
    LESS_THAN=lambda a, b, c: (a < b) * 1., GREATER_THAN=lambda a, b, c: (a > b) * 1., SIGN=lambda a, b, c: np.sign(a),
    COMPARE=lambda a, b, c: (np.abs(a - b) <= np.maximum(c, 1e-5)) * 1., ROUND=lambda a, b, c: np.floor(a + .5),
    FLOOR=lambda a, b, c: np.floor(a), CEIL=lambda a, b, c: np.ceil(a), FRACT=lambda a, b, c: a - np.floor(a),
    TRUNC=lambda a, b, c: np.trunc(a), ABSOLUTE=lambda a, b, c: np.abs(a), SQRT=lambda a, b, c: np.sqrt(np.maximum(a, 0)),
    MODULO=lambda a, b, c: np.where(b == 0, 0, np.fmod(a, np.where(b == 0, 1, b))), SINE=lambda a, b, c: np.sin(a),
    COSINE=lambda a, b, c: np.cos(a), SNAP=lambda a, b, c: np.where(b == 0, 0, np.floor(a / np.where(b == 0, 1, b)) * b),
    PINGPONG=lambda a, b, c: np.where(b == 0, 0, np.abs((a / np.where(b == 0, 1, b) + 1) % 2 - 1) * b))


class Shader:
    """Evaluates a node tree for every pixel of a texture."""

    def __init__(self, tree, load):
        self.load, self.images, self.coordinates, self.grid, self.main, self.cache = load, [], False, None, None, {}
        self.missing = None
        output = tree.get_output_node("ALL") or next((n for n in tree.nodes if n.type == "OUTPUT_MATERIAL"), None)
        if not output or not output.inputs["Surface"].is_linked:
            raise NotImplementedError("No surface")
        self.surface = output.inputs["Surface"]

    def run(self):
        """Colour, opacity and the image both are taken from unchanged, if any."""
        # A first pass over a single pixel finds the images
        self.grid = np.full((1, 1, 3), .5, np.float32)
        self.shade(self.surface, [])
        self.cache.clear()
        if self.images:
            node, stack, image, _ = self.main = self.images[0]
            width, height = image.size
        else:
            width = height = SIZE if self.coordinates else 1
        y, x = np.mgrid[0:height, 0:width].astype(np.float32)
        self.grid = np.stack([(x + .5) / width, (y + .5) / height, np.zeros_like(x)], axis=-1)
        color, alpha = self.shade(self.surface, [])
        same = None
        if self.main:
            source, opacity = self.sample(self.main)
            if color is source and (alpha is opacity or np.ndim(alpha) == 0 and alpha == 1 and opacity.min() >= 1):
                same = self.main[2]
        color = np.broadcast_to(vector(color), (height, width, 3))
        alpha = np.broadcast_to(number(alpha), (height, width))
        return color, alpha, same

    # ------------------------------------------------------------ shaders

    def shade(self, socket, stack):
        if not socket.is_linked:
            return np.zeros(3, np.float32), np.float32(1)
        link = socket.links[0]
        node, out = link.from_node, link.from_socket
        kind = node.type
        if kind == "REROUTE":
            return self.shade(node.inputs[0], stack)
        if kind == "GROUP":
            return self.shade(self.inside(node, out), stack + [node])
        if kind == "GROUP_INPUT":
            return self.shade(self.outside(stack[-1], out), stack[:-1])
        if kind == "MIX_SHADER":
            factor = np.clip(number(self.read(node.inputs[0], stack)), 0, 1)
            if factor.ndim == 0 and factor in (0, 1):
                return self.shade(node.inputs[1 + int(factor)], stack)
            (a, x), (b, y) = self.shade(node.inputs[1], stack), self.shade(node.inputs[2], stack)
            # Transparent parts have no colour of their own
            alpha = x + (y - x) * factor
            share = np.where(alpha > 1e-6, y * factor / np.maximum(alpha, 1e-6), factor)
            return vector(a) + (vector(b) - vector(a)) * vector(share), alpha
        if kind == "ADD_SHADER":
            (a, x), (b, y) = self.shade(node.inputs[0], stack), self.shade(node.inputs[1], stack)
            return vector(a) + vector(b), np.minimum(x + y, 1)
        if kind in {"BSDF_TRANSPARENT", "HOLDOUT"}:
            return np.zeros(3, np.float32), np.float32(0)
        if kind == "EMISSION":
            strength = np.minimum(number(self.read(node.inputs["Strength"], stack)), 1)
            color = self.read(node.inputs["Color"], stack)
            return color if strength.ndim == 0 and strength == 1 else vector(color) * vector(strength), np.float32(1)
        if kind in {"BSDF_PRINCIPLED", "EEVEE_SPECULAR"}:
            color = self.read(node.inputs["Base Color"], stack)
            alpha = self.read(node.inputs["Alpha"], stack) if "Alpha" in node.inputs else np.float32(1)
            glow = node.inputs.get("Emission Color") or node.inputs.get("Emission")
            strength = node.inputs.get("Emission Strength")
            if glow and (glow.is_linked or max(glow.default_value[:3]) > 0) and \
                    (not strength or strength.is_linked or strength.default_value > 0):
                glow = vector(self.read(glow, stack)) * vector(self.read(strength, stack) if strength else 1)
                color = np.minimum(vector(color) + glow, 1)
            return color, alpha
        color = node.inputs.get("Color") or node.inputs.get("Base Color")
        if not color:
            raise NotImplementedError(kind)
        return self.read(color, stack), np.float32(1)

    @staticmethod
    def inside(node, out):
        end = next((n for n in node.node_tree.nodes if n.type == "GROUP_OUTPUT" and n.is_active_output), None)
        inner = next((s for s in end.inputs if s.identifier == out.identifier), None) if end else None
        if not inner:
            raise NotImplementedError("Group")
        return inner

    @staticmethod
    def outside(node, out):
        return next(s for s in node.inputs if s.identifier == out.identifier)

    # ------------------------------------------------------------- values

    def read(self, socket, stack):
        if not socket.is_linked:
            value = getattr(socket, "default_value", 0)
            return np.float32(value) if isinstance(value, (int, float)) else np.array(value[:3], np.float32)
        link = socket.links[0]
        key = (link.from_node.as_pointer(), link.from_socket.identifier, tuple(n.as_pointer() for n in stack))
        if key not in self.cache:
            self.cache[key] = self.output(link.from_node, link.from_socket, stack)
        return self.cache[key]

    def sample(self, entry):
        """Pixels of an image at the coordinates of the main one."""
        node, stack, image, origin = entry
        key = ("image", node.as_pointer(), tuple(n.as_pointer() for n in stack))
        if key not in self.cache:
            color, alpha = pixels(image)
            height, width = self.grid.shape[:2]
            if origin != self.main[3] or alpha.shape != (height, width):
                where = self.grid
                if origin != self.main[3] and self.main[3] is None:
                    where = np.broadcast_to(vector(self.read(node.inputs["Vector"], stack)), self.grid.shape)
                column = np.floor((where[..., 0] % 1) * alpha.shape[1]).astype(int) % alpha.shape[1]
                row = np.floor((where[..., 1] % 1) * alpha.shape[0]).astype(int) % alpha.shape[0]
                color, alpha = color[row, column], alpha[row, column]
            self.cache[key] = color, alpha
        return self.cache[key]

    def origin(self, socket, stack):
        """Identifies where an image gets its coordinates from. None is the active UV map."""
        while socket.is_linked:
            link = socket.links[0]
            if link.from_node.type == "REROUTE":
                socket = link.from_node.inputs[0]
            elif link.from_node.type == "GROUP_INPUT" and stack:
                socket, stack = self.outside(stack[-1], link.from_socket), stack[:-1]
            elif link.from_node.type == "TEX_COORD" and link.from_socket.name == "UV":
                return None
            else:
                return link.from_node.as_pointer(), link.from_socket.identifier, tuple(n.as_pointer() for n in stack)
        return None

    def output(self, node, out, stack):
        kind = node.type
        inputs = [s for s in node.inputs if s.enabled]
        value = lambda i: self.read(inputs[i], stack)
        if kind == "TEX_IMAGE":
            image = self.load(node)
            if not image:
                if node.image:
                    self.missing = node.image
                raise NotImplementedError("Missing image")
            entry = (node, stack, image, self.origin(node.inputs["Vector"], stack))
            if not self.main:
                self.images.append(entry)
                return np.full((1, 1, 3), .5, np.float32) if out.name == "Color" else np.full((1, 1), .5, np.float32)
            return self.sample(entry)[0 if out.name == "Color" else 1]
        if kind == "REROUTE":
            return value(0)
        if kind == "GROUP":
            return self.read(self.inside(node, out), stack + [node])
        if kind == "GROUP_INPUT":
            return self.read(self.outside(stack[-1], out), stack[:-1])
        if kind == "TEX_COORD" and out.name == "UV" or kind == "UVMAP":
            self.coordinates = True
            return self.grid
        if kind in {"RGB", "VALUE"}:
            found = node.outputs[0].default_value
            return np.float32(found) if kind == "VALUE" else np.array(found[:3], np.float32)
        if kind in {"MIX", "MIX_RGB"}:
            factor = number(value(0))
            if kind == "MIX_RGB" or node.data_type == "RGBA":
                if kind == "MIX_RGB" or node.clamp_factor:
                    factor = np.clip(factor, 0, 1)
                if node.blend_type == "MIX" and factor.ndim == 0 and factor in (0, 1):
                    return value(1 + int(factor))
                a, b = vector(value(1)), vector(value(2))
                result = a + (BLENDS[node.blend_type](a, b) - a) * vector(factor)
                return np.clip(result, 0, 1) if getattr(node, "use_clamp", False) or getattr(node, "clamp_result", False) else result
            factor = np.clip(factor, 0, 1) if node.clamp_factor else factor
            if node.data_type == "FLOAT":
                a, b = number(value(1)), number(value(2))
                return a + (b - a) * factor
            a, b = vector(value(1)), vector(value(2))
            return a + (b - a) * vector(factor)
        if kind == "MATH":
            values = [number(value(i)) for i in range(len(inputs))] + [np.float32(0)] * 3
            result = MATHS[node.operation](*values[:3])
            return np.clip(result, 0, 1) if node.use_clamp else result
        if kind == "VECT_MATH" and node.operation in MATHS:
            values = [vector(value(i)) for i in range(len(inputs))] + [np.zeros(3, np.float32)] * 3
            return MATHS[node.operation](*values[:3])
        if kind == "VECT_MATH" and node.operation == "SCALE":
            return vector(value(0)) * vector(number(value(1)))
        if kind == "CLAMP":
            return np.clip(number(value(0)), number(value(1)), number(value(2)))
        if kind == "MAP_RANGE" and node.data_type == "FLOAT" and node.interpolation_type == "LINEAR":
            x, low, high, start, end = (number(value(i)) for i in range(5))
            part = (x - low) / np.where(high == low, 1, high - low)
            return start + (np.clip(part, 0, 1) if node.clamp else part) * (end - start)
        if kind in {"SEPXYZ", "SEPRGB"} or kind == "SEPARATE_COLOR" and node.mode == "RGB":
            return vector(value(0))[..., list(node.outputs).index(out)]
        if kind in {"COMBXYZ", "COMBRGB"} or kind == "COMBINE_COLOR" and node.mode == "RGB":
            parts = np.broadcast_arrays(*(number(value(i)) for i in range(3)))
            return np.stack(parts, axis=-1)
        if kind == "MAPPING" and node.vector_type in {"POINT", "TEXTURE"}:
            from mathutils import Euler, Matrix
            places = [np.array(self.read(node.inputs[n], stack)) if n in node.inputs else np.float32(d)
                      for n, d in (("Location", 0), ("Rotation", 0), ("Scale", 1))]
            matrix = Matrix.LocRotScale(vector(places[0]).tolist(), Euler(vector(places[1]).tolist()), vector(places[2]).tolist())
            matrix = np.array(matrix.inverted() if node.vector_type == "TEXTURE" else matrix, np.float32)
            return vector(value(0)) @ matrix[:3, :3].T + matrix[:3, 3]
        if kind == "VALTORGB":
            return self.ramp(node, number(value(0)))[0 if out.name == "Color" else 1]
        if kind == "RGBTOBW":
            return number(value(0))
        if kind == "INVERT":
            color = vector(value(1))
            return color + (1 - 2 * color) * vector(number(value(0)))
        if kind == "GAMMA":
            return np.maximum(vector(value(0)), 0) ** vector(number(value(1)))
        if kind == "BRIGHTCONTRAST":
            color, bright, contrast = vector(value(0)), number(value(1)), number(value(2))
            return np.maximum(color * vector(1 + contrast) + vector(bright - contrast * .5), 0)
        if kind == "HUE_SAT":
            return self.shifted([self.read(node.inputs[n], stack) for n in ("Hue", "Saturation", "Value", "Fac", "Color")])
        if kind == "LAYER_WEIGHT":
            return np.float32(0)  # As if looking straight at the surface
        if kind == "FRESNEL":
            return np.float32(.04)
        if kind == "AMBIENT_OCCLUSION":
            return value(0) if out.name == "Color" else np.float32(1)
        raise NotImplementedError(kind)

    @staticmethod
    def ramp(node, factor):
        # Sampling the ramp itself keeps every interpolation of Blender
        steps = np.array([node.color_ramp.evaluate(i / 1024) for i in range(1025)], np.float32)
        found = steps[np.rint(np.clip(factor, 0, 1) * 1024).astype(int)]
        return found[..., :3], found[..., 3]

    @staticmethod
    def shifted(values):
        hue, saturation, brightness, factor, color = values
        color = vector(color)
        flat = color.reshape(-1, 3)
        unique, where = np.unique(np.rint(flat * 4095), axis=0, return_inverse=True)
        if np.ndim(hue) or np.ndim(saturation) or np.ndim(brightness) or np.ndim(factor):
            raise NotImplementedError("Varying hue")
        out = []
        for row in unique / 4095:
            h, s, v = colorsys.rgb_to_hsv(*row)
            out.append(colorsys.hsv_to_rgb((h + float(hue) + .5) % 1, min(max(s * float(saturation), 0), 1), v * float(brightness)))
        result = np.array(out, np.float32)[where.ravel()].reshape(color.shape)
        return color + (result - color) * float(factor)


def write(path, color, alpha):
    height, width = alpha.shape
    data = np.empty((height, width, 4), np.float32)
    data[:, :, :3], data[:, :, 3] = encoded(color), np.clip(alpha, 0, 1)
    # One colour needs no more than one pixel
    if (np.abs(data - data[0, 0]) < 1e-6).all():
        data, width, height = data[:1, :1], 1, 1
    image = bpy.data.images.new("MI material", width, height, alpha=True, float_buffer=False)
    image.alpha_mode = "STRAIGHT"
    image.pixels.foreach_set(data.ravel())
    image.file_format = "PNG"
    image.filepath_raw = str(path)
    image.save()
    bpy.data.images.remove(image)


def texture(material, path, load, save):
    """Write the texture of a material.

    load returns the usable image of an image node, save writes an image as it
    is. Returns the image node that decides about texture coordinates with the
    groups around it, and an image that is missing.
    """
    tree = material.node_tree if material and material.use_nodes else None
    color = tuple(material.diffuse_color) if material else (1, 1, 1, 1)
    missing = None
    if tree and any(n.type == "OUTPUT_MATERIAL" for n in tree.nodes):
        shader = None
        try:
            shader = Shader(tree, load)
            found, alpha, same = shader.run()
            if same:
                try:
                    save(same, path)
                except RuntimeError:
                    write(path, found, alpha)
            else:
                write(path, found, alpha)
            return shader.main[:2] if shader.main else None, None
        except (NotImplementedError, KeyError, StopIteration, IndexError, ValueError, TypeError, AttributeError):
            missing = shader and shader.missing
        # Rather the plain image than no texture at all
        todo, seen = [(tree, [])], set()
        while todo:
            current, stack = todo.pop(0)
            if current in seen:
                continue
            seen.add(current)
            for node in current.nodes:
                image = load(node) if node.type == "TEX_IMAGE" else None
                if image:
                    save(image, path)
                    return (node, stack), None
                if node.type == "GROUP" and node.node_tree:
                    todo.append((node.node_tree, stack + [node]))
        principled = next((n for n in tree.nodes if n.type == "BSDF_PRINCIPLED"), None)
        if principled:
            color = tuple(principled.inputs["Base Color"].default_value)
    write(path, np.array(color[:3], np.float32).reshape(1, 1, 3), np.array([[color[3]]], np.float32))
    return None, missing
