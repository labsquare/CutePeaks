# CutePeaks

![](https://travis-ci.org/labsquare/CutePeaks.svg)
[![Join the chat at https://gitter.im/labsquare/CutePeaks](https://badges.gitter.im/labsquare/CutePeaks.svg)](https://gitter.im/labsquare/CutePeaks?utm_source=badge&utm_medium=badge&utm_campaign=pr-badge&utm_content=badge) [![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.824555.svg)](https://doi.org/10.5281/zenodo.824555)


A simple viewer for Sanger trace file made with Qt6.
Supports AB1 and SCF 3.0 file formats.

![Preview](https://raw.githubusercontent.com/labsquare/CutePeaks/master/cutepeaks.gif)


# Installation
## Windows 
[Download windows binary](https://github.com/labsquare/CutePeaks/releases/download/0.2.0/cutepeaks-0.2.0-win32.exe)

## MacOSX 
[Downlad MacOS binary](https://github.com/labsquare/CutePeaks/releases/download/0.2.0/cutepeaks-0.2.0-macosx.dmg)

## Linux
Linux binary is available as [AppImage](http://appimage.org/).
Download the AppImage from [here](https://github.com/labsquare/CutePeaks/releases).
Run it as follow:


    chmod +x cutepeaks-0.2.0-linux-x86_64.appimage
    ./cutepeaks-0.2.0-linux-x86_64.appimage


## Compilation
### Prerequisites
#### Install Qt ≥ 6.3

CutePeaks needs the Qt 6 `base` and `svg` modules.

**From website**: Download Qt ≥ 6.3 from https://www.qt.io/.

**From Ubuntu** (≥ 24.04):

    sudo apt install qt6-base-dev qt6-svg-dev qmake6

**From Fedora**:

    sudo dnf install qt6-qtbase-devel qt6-qtsvg-devel

### Compile CutePeaks
Be sure you are using the Qt 6 version of qmake (≥ 6.3). It is usually called `qmake6`. Then launch the compilation from CutePeaks folder as follow.

     qmake6 --version
     qmake6
     make
     sudo make install

## Usage

CutePeaks supports following trace file formats:

- *.ab1
- *.scf

## How to cite CutePeaks
Labsquare Team (2017). CutePeaks: a simple Sanger trace file. Available online at https://github.com/labsquare/CutePeaks doi:10.5281/zenodo.824555
