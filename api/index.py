import os
import sys

ROOT_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
AUTH_API_DIR = os.path.join(ROOT_DIR, "auth_api")
if AUTH_API_DIR not in sys.path:
    sys.path.insert(0, AUTH_API_DIR)

from main import app  # noqa: E402, F401
