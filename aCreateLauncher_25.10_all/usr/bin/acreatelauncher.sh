#!/usr/bin/env bash
# Title: Ashers Create a Launcher the new way.
# Author: Asher Simcha
# _____/\\\\\\\\\________/\\\\\\\\\\\____/\\\________/\\\__/\\\\\\\\\\\\\\\____/\\\\\\\\\_____        
#  ___/\\\\\\\\\\\\\____/\\\/////////\\\_\/\\\_______\/\\\_\/\\\///////////___/\\\///////\\\___       
#   __/\\\/////////\\\__\//\\\______\///__\/\\\_______\/\\\_\/\\\_____________\/\\\_____\/\\\___      
#    _\/\\\_______\/\\\___\////\\\_________\/\\\\\\\\\\\\\\\_\/\\\\\\\\\\\_____\/\\\\\\\\\\\/____     
#     _\/\\\\\\\\\\\\\\\______\////\\\______\/\\\/////////\\\_\/\\\///////______\/\\\//////\\\____    
#      _\/\\\/////////\\\_________\////\\\___\/\\\_______\/\\\_\/\\\_____________\/\\\____\//\\\___   
#       _\/\\\_______\/\\\__/\\\______\//\\\__\/\\\_______\/\\\_\/\\\_____________\/\\\_____\//\\\__  
#        _\/\\\_______\/\\\_\///\\\\\\\\\\\/___\/\\\_______\/\\\_\/\\\\\\\\\\\\\\\_\/\\\______\//\\\_ 
#         _\///________\///____\///////////_____\///________\///__\///////////////__\///________\///__2025
#         All Right Reserved 2025
# Additional Authors: 
# Additional Authors: 
# Filename: 
# Description: Creates a Launcher that works with atoggle.
# Additional_Notes: gives options of start: All ways on top, Below other Windows, start Hidden, full screen, and sticky
# Additional_Notes: you can have the application toggled or run just one instance
# Additional_Notes: you have the option of even always kill if it's running.
# Additional_Notes: No matter what your Launcher needs are it's ready for you now.
# Additional_Notes: 
# Version: 25.10
VERSION="25.10"
# Date: 10-17-2025
# Last_Modified: 10-17-2025
# Last_Modified: 
# Source: 
# Additional_Sources: 
# License: All Right Reserved 2025
# Additional_Licenses: 
# Credits: 
# Additional Credits: 
# Additional Credits: 
# Audio_Location: 
# Location_of_the_Video: 
# Embed_YouTube: 
# Website_For_Video: 
# Start_Time: 
# Parent_File: 
# Sibling_File: 
# Sibling_File: 
# Child_File: 
# Child_File: 
# Linkable: 1
# Display_Links: 1
# Display_Code: 1
# Visible: 1
# Article: 

# compile options: 

# Start Your Script Here
DEBUG=0 # turns debugging off
# DEBUG=1 # turns debugging on

Creator="Gregory Wienands"
CompanyName="ashersprograms"
CompanyNameProper="Ashers Programs.com"
ProgramsName="acreatelauncher.sh"
ProgramsNameProper="A Create Launcher"
ProgramsNameShort="acreatelauncher"
ProgramsFolder="acreatelauncher"
 
URL_LINK="https://www.$CompanyName.com"

IconLocation="/usr/share/icons/$ProgramsNameShort.png"
Application_Yad="/usr/bin/yad"

function HelpDesktop(){
  [ "$DEBUG" -eq 1 ] && printf "function HelpDesktop line: %i\n" "$LINENO"
  yad_results=$($Application_Yad \
    --window-icon=$IconLocation \
    --title="$ProgramsNameProper :Help" \
    --text-info \
    --width=800 \
    --height=600 \
    --fontname="monospace 12" \
    --wrap \
    --image=$IconLocation \
    --center \
    --button="Close!gtk-close":1 \
    --button="OK!gtk-ok":0 \
    --filename=<(cat <<EOF
$ProgramsNameProper $VERSION
Help Section
A Create Launcher is a new way to create a launcher with many options\n
    
    You can toggle the desktop application ON and OFF.
    
    You can make sure only one instance of the desktop application is running at a time.
    
    You can make a turn off Launcher for just turning off a program, good for background 
    programs that you only want to run sometimes and it's worth 
    leaving them run most of the time.
    
    Start: As a Sticky, being seen on all desktops.
    
    Start: Hidden, and bring it up when your ready.
    
    Start: All Ways on Top or Start: Below other Windows
    
    
    *** if the programs is in your executable path then just use the name of the path. Otherwise
    *** if you use full path then use the option -s or -S
    
    **** if the location of the icon is either /usr/share/icons or /usr/share/pixmaps just use the name with NO extentions
    **** for example /usr/share/icons/acreatelauncher.png would be 'acreatelauncher'

EOF
))
    results=$?
    case $results in
        0) # OK
            main
            ;;
        1) # Quit
            exit 0
            ;;
        *)
            [ "$DEBUG" -eq 1 ] && printf "out of bounds line: %i\n" "$LINENO"
            exit 1;
            ;;
    esac
}
function Help(){
stars="*******************************************************************************"
    printf "%b\n" "
$stars
$stars
******************* Created by: $CompanyNameProper ***************************
$stars
***************************** $ProgramsNameProper ****************************************
$stars
Purpose: 
$ProgramsName: is a next generation application making it ideal for anyone
looking to enhance their 

Description of the script functions are:
Syntax: Script Template [-C|D|e|E:|h|H|l|L|M|R:|S:|t:|T:|V|W:|x|X|y|Y]
options:
D               Debug, Display Developers Information
e               Display examples of how to use this program in terminal mode
h               Display this Help Section
i \"<input>\"  example input

$stars
$stars
        $ProgramsNameProper, Created by: $Creator $CompanyNameProper
        $URL_LINK
$stars"
}
function Examples(){
    local stars
    stars="*******************************************************************************"
printf "%b\n" "
$stars
$stars
******************* Created by: $CompanyNameProper ***************************
$stars
***************************** $ProgramsNameProper ****************************************
$stars

This is the examples section of $ProgramsNameProper

To get examples type:
$ProgramsName -e

To get the Help section type:
$ProgramsName -h

To get the Input type:
$ProgramsName -i \"This is the input\"

$stars
********************** About Debugging ****************************************
$stars

# To get Examples to run in Debugging Mode you can use either
# Must be done in exact order.
$ProgramsName -h -D 


$stars
$stars
$ProgramsNameProper, Created by: $Creator $CompanyNameProper
$URL_LINK
$stars"
}
function License(){
    printf "Copyright 2025 %s %s\n" "$Creator" "$CompanyNameProper"
    printf "%s\n" "$URL_LINK"
}
function main(){
    [ "$DEBUG" -eq 1 ] && printf "function main line: %i\n" "$LINENO"
    local yad_results
    local results
    local text_output
    
    text_output="A Create Launcher is a new way to create a launcher with many options\n
    *** if the programs is in your executable path then just use the name of the path. Otherwise
    *** if you use full path then use the option -s or -S
    
    **** if the location of the icon is either /usr/share/icons or /usr/share/pixmaps just use the name with NO extentions
    **** for example /usr/share/icons/acreatelauncher.png would be 'acreatelauncher'.
    "
    START_ON_TOP="FALSE"
    START_BELOW_OTHERS="FALSE"
    START_HIDDEN="FALSE"
    START_FULLSCREEN="FALSE"
    START_STICKY="FALSE"
    RUN_IN_TERMINAL="FALSE"
    USE_START_UP_NOTIFICATION="FALSE"
    yad_results=$($Application_Yad \
            --form \
            --window-icon="$IconLocation" \
            --title "$ProgramsNameProper" \
            --width="700" \
            --center \
            --image=$IconLocation \
            --text "$text_output"\
            --field="Proper name of Application: " "" \
            --field="Comment: " ""\
            --field="Program to Start***:" ""\
            --field="Command: " ""\
            --field="Working Directory: " "" \
            --field="Icons Location: ****" ""\
            --field="Start: Always On Top:CHK" "$START_ON_TOP" \
            --field="Start: Always Below Other Windows:CHK" "$START_BELOW_OTHERS" \
            --field="Start: Minimized:CHK" "$START_HIDDEN" \
            --field="Start: Full Screen:CHK" "$START_FULLSCREEN" \
            --field="Start: Sticky, display on all Windows:CHK" "$START_STICKY" \
            --field="Use startup notication:CHK" "$USE_START_UP_NOTIFICATION" \
            --field="Run in Terminal:CHK" "$RUN_IN_TERMINAL" \
            --button="Help!gtk-help:3" \
            --button="Main Window!gtk-main:2" \
            --button="Close!gtk-close:1" \
            --button="Create!gtk-ok:0" \
            )
    results=$?
    case $results in
        0) # Save
            echo "Save section yad_results: $yad_results"
            ;;
        1) # Quit
            exit 0
            ;;
        2) # Cancel
            main
            ;;
        3) # Help
            HelpDesktop
            ;;
        *)
            [ "$DEBUG" -eq 1 ] && printf "out of bounds line: %i\n" "$LINENO"
            exit 1;
            ;;
    esac
    
    
    printf "This is the main part of the program\n"
#     if [ -n "$EXAMPLE_INPUT" ]; then
#         printf "EXAMPLE_INPUT was used: %s\n" "$EXAMPLE_INPUT"
#     fi
    
}
AmountOfParams=$#
# while getopts "Dehi:l" option; do
while getopts "Dehl" option; do
    case $option in
    D) # debug on
        DEBUG=1
        ;;
    e) # examples
        Examples
        exit 0;;
    h) # help
        Help
        exit 0;;
    l) # license
        License
        exit 0;;
#     i) # keycode
#         EXAMPLE_INPUT="${OPTARG}"
#         ;;
    :) # If expected argument omitted:
        [ $DEBUG -eq 1 ] && printf "Error: -%s requires an argument." "${OPTARG}"
        Help
        exit 1;;
    \?) # Invalid option
        Help
        exit 1;;
    esac
done 
# if [ "$AmountOfParams" -eq 0 ]; then
#     [ "$DEBUG" -eq 1 ] && printf "There where zero command line arguments given line: %i\n" "$LINENO"
#     Help
#     exit 1;
# fi
main
# EOF
