import importlib
import os
import sys
from core.providers.vad.base import VADProviderBase
from config.logger import setup_logging

TAG = __name__
logger = setup_logging()

# 添加项目根目录到Python路径
current_dir = os.path.dirname(os.path.abspath(__file__))
project_root = os.path.abspath(os.path.join(current_dir, "..", ".."))
if project_root not in sys.path:
    sys.path.insert(0, project_root)


def create_instance(class_name: str, *args, **kwargs) -> VADProviderBase:
    """Factory method to create VAD instance"""
    provider_path = os.path.join(project_root, "core", "providers", "vad", f"{class_name}.py")
    if os.path.exists(provider_path):
        lib_name = f"core.providers.vad.{class_name}"
        if lib_name not in sys.modules:
            sys.modules[lib_name] = importlib.import_module(f"{lib_name}")
        return sys.modules[lib_name].VADProvider(*args, **kwargs)

    raise ValueError(f"Unsupported VAD type: {class_name}, please check if type is correctly set in config")
