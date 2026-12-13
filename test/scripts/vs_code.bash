#!/bin/bash



pushd ../../../..
if [ -f ./install/setup.bash ] ; then
    source ./install/setup.bash
fi

code ./sick_scan_xd_vscode.code-workspace
popd 
