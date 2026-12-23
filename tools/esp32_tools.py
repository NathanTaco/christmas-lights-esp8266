"""Before an ESP32 build: its image tool needs a Python module that PlatformIO does not bring along."""
Import("env")  # noqa: F821 (provided by PlatformIO)

try:
    import intelhex  # noqa: F401
except ImportError:
    env.Execute("$PYTHONEXE -m pip install --quiet intelhex==2.3.0")  # noqa: F821
