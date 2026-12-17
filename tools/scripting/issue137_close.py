"""Quit the issue 137 probe session.

    python tools/scripting/issue137_close.py -s issue137
"""

import nsmbu

session = nsmbu.session("issue137")
session.close()
