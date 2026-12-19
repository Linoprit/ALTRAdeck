"""Runtime loader for Adafruit GFX fonts stored on the MPY filesystem."""

_FONT_CACHE = {}


def load_font_data(name):
    if not isinstance(name, str):
        raise TypeError("font name must be a string")
    if name.endswith(".py"):
        name = name[:-3]
    if not name or not all(
        "0" <= character <= "9"
        or "A" <= character <= "Z"
        or "a" <= character <= "z"
        or character == "_"
        for character in name
    ):
        raise ValueError("font name must be a module name")

    if name in _FONT_CACHE:
        return _FONT_CACHE[name]

    path = "/ALTRAassets/fonts/" + name + ".py"
    with open(path, "r") as font_file:
        source = font_file.read()
    namespace = {}
    exec(source, namespace)
    font_data = namespace["FONT_DATA"]
    _FONT_CACHE[name] = font_data
    return font_data
