from setuptools import setup, find_packages
import os

setup(
    name="veldradb",
    version="1.0.0",
    description="Python bindings for VeldraDB (Embedded ECS Game Database)",
    author="Veldra Engine Team",
    packages=find_packages(),
    classifiers=[
        "Programming Language :: Python :: 3",
        "Operating System :: OS Independent",
    ],
    python_requires=">=3.6",
)
