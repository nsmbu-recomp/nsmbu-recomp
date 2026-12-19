"""Yellow-block measurement for the 1-1 ground-step check."""
from PIL import Image


def yellow_min_x(image):
    """Left edge of the yellow ? block, or None when that block is absent."""
    pixels = image.convert("RGB").load()
    width, height = image.size
    xs = []
    y1 = min(430, height)
    x1 = min(1200, width)
    for y in range(min(300, y1), y1):
        for x in range(min(400, x1), x1):
            red, green, blue = pixels[x, y]
            if red > 220 and 170 < green < 230 and blue < 60:
                xs.append(x)
    if not xs:
        return None
    return min(xs)


def classify(deltas):
    """Name the ground step. One leading zero is a repeated present."""
    if not deltas:
        return "unknown"
    body = [abs(delta) for delta in deltas]
    if any(delta >= 24 for delta in body):
        return "split"
    nonzero = [delta for delta in body if delta != 0]
    if not nonzero or body.count(0) > 1:
        return "unknown"
    if all(2 <= delta <= 6 for delta in nonzero):
        return "sample"
    if all(7 <= delta <= 12 for delta in nonzero):
        return "logic-step"
    return "unknown"


def report(paths):
    mins = [yellow_min_x(Image.open(path)) for path in paths]
    print("frames:", " ".join(paths))
    if any(value is None for value in mins):
        print("yellow-min-x: missing")
        return 1
    deltas = [mins[i + 1] - mins[i] for i in range(len(mins) - 1)]
    print("yellow-min-x:", " ".join(str(value) for value in mins))
    print("deltas:", " ".join(str(delta) for delta in deltas))
    print("class:", classify(deltas))
    return 0
