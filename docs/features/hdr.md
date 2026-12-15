# HDR output

The TV window on Windows and Linux can use HDR.
The control stays off until you turn it on.
The GamePad window stays SDR.
macOS and Android stay SDR.

## Turn HDR on

Turn on HDR for the display in Windows, or in your Linux compositor.
Then open **Settings → Graphics → HDR output** and choose **HDR**.
The default is **SDR**.

## Choose a format

**Auto** uses scRGB when the graphics driver offers it.
Otherwise **Auto** uses HDR10.
**scRGB** is a 16-bit linear signal.
**HDR10** is a 10-bit PQ signal.

The map runs after the game has finished its 8-bit picture.
It cannot restore light that the game already clipped.

## Set the brightness

Paper white is the brightness of normal white, including the HUD.
The default is 240 nits.
You can set it from 80 to 500 nits.

Highlight expansion is the HDR effect.
The default is 0.
At 0, HDR aims to match SDR.
A higher value makes bright areas brighter than normal white.

Exposure starts at 0.
Automatic peak brightness stays on.
When the display reports no usable headroom, automatic peak uses 1025 nits.
With automatic peak off, you can set peak brightness from 200 to 4000 nits.

## Screenshots

Screenshots stay SDR.
The port saves the picture from before the HDR map.

## If the display is not in HDR

On Windows you can still choose HDR.
Windows shows that picture as SDR until **Use HDR** is on for that display.

On Linux, turn on HDR in the compositor for the display that contains the TV window.
If the game is running through XWayland, choose **HDR** and restart the game so it uses Wayland.

If the driver offers no HDR format, the setting stays on SDR.
