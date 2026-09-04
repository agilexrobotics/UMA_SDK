from pathlib import Path

from setuptools import find_packages, setup


ROOT = Path(__file__).parent
README = ROOT / "README.md"

setup(
    name="tego-sdk",
    version="0.1.0",
    description="Pure Python CAN SDK for the Tego controller",
    long_description=README.read_text(encoding="utf-8") if README.is_file() else "",
    long_description_content_type="text/markdown",
    python_requires=">=3.9",
    install_requires=["python-can>=4.0"],
    extras_require={"dev": ["pytest>=7.0"]},
    classifiers=[
        "Programming Language :: Python :: 3",
        "Operating System :: POSIX :: Linux",
    ],
    packages=find_packages(include=["core", "core.*", "model", "model.*", "protocol", "protocol.*"]),
    py_modules=["tego_sdk", "version"],
    package_data={"core": ["py.typed"]},
)
