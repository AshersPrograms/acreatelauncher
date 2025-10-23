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
# Parent_File: atoggle (The engine for application manipulation)
# Sibling_File: acreatelauncher (ELF Version)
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
DESKTOP_LOCATION="$HOME/Desktop"
IconLocation="/usr/share/icons/$ProgramsNameShort.png"
Application_Yad="/usr/bin/yad"
Program_Atoggle="atoggle"
SHOW_EXAMPLES=0 # Show Examples section
SHOW_HELP=0 # Show Help
SHOW_LICENSE=0 # Show License
FAULT=0

PROPER_NAME="" # Gloval Name
COMMENT="" # Global Comment
COMMAND="" # Global Command
WORKING_DIR="" # Global Working directory
ICON_LOCATION="" # Global Icon location
START_ON_TOP="FALSE" # Global Start on top
START_BELOW_OTHERS="FALSE" # Global start below other windows
START_HIDDEN="FALSE" # Global start Hidden
START_FULLSCREEN="FALSE" # Global start Full screen
START_STICKY="FALSE" # Global Sticky to all desktops
RUN_IN_TERMINAL="FALSE" # Global Run in terminal
USE_START_UP_NOTIFICATION="FALSE" # Global use start up notification
TOGGLE="FALSE" # Global Toggle the program
ONE_INSTANCE="FALSE" # Global only one instance
TURN_OFF="FALSE" # Global turn off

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
function SaveToDesktop(){
    local yad_results
    yad_results="$1"
    
#     IFS='|' read -r \
#     ProperName Comment Command WorkingDir IconLocation \
#     StartNotification RunInTerminal Toggle OneInstance TurnOff \
#     OnTop BelowOthers Hidden FullScreen Sticky <<< "$yad_results"
    
    IFS='|' read -r \
    PROPER_NAME COMMENT COMMAND WORKING_DIR ICON_LOCATION \
    USE_START_UP_NOTIFICATION RUN_IN_TERMINAL TOGGLE ONE_INSTANCE TURN_OFF \
    START_ON_TOP START_BELOW_OTHERS START_HIDDEN START_FULLSCREEN START_STICKY <<< "$yad_results"
    if [ "$DEBUG" -eq 1 ]; then
        printf "%b\n" "yad_results: $yad_results line: $LINENO"
        printf "PROPER_NAME: %s line: %i\n" "$PROPER_NAME" "$LINENO"
        printf "COMMENT: %s line: %i\n" "$COMMENT" "$LINENO"
        printf "COMMAND: %s line: %i\n" "$COMMAND" "$LINENO"
        printf "WORKING_DIR: %s line: %i\n" "$WORKING_DIR" "$LINENO"
        printf "ICON_LOCATION: %s line: %i\n" "$ICON_LOCATION" "$LINENO"
        
        printf "USE_START_UP_NOTIFICATION: %s line: %i\n" "$USE_START_UP_NOTIFICATION" "$LINENO"
        printf "RUN_IN_TERMINAL: %s line: %i\n" "$RUN_IN_TERMINAL" "$LINENO"
        printf "TOGGLE: %s line: %i\n" "$TOGGLE" "$LINENO"
        printf "ONE_INSTANCE: %s line: %i\n" "$ONE_INSTANCE" "$LINENO"
        printf "TURN_OFF: %s line: %i\n" "$TURN_OFF" "$LINENO"
        
        printf "START_ON_TOP: %s line: %i\n" "$START_ON_TOP" "$LINENO"
        printf "START_BELOW_OTHERS: %s line: %i\n" "$START_BELOW_OTHERS" "$LINENO"
        printf "START_HIDDEN: %s line: %i\n" "$START_HIDDEN" "$LINENO"
        printf "START_FULLSCREEN: %s line: %i\n" "$START_FULLSCREEN" "$LINENO"
        printf "START_STICKY: %s line: %i\n" "$START_STICKY" "$LINENO"
    fi
    local output
    local outfile
    local TOGGLE_ACTIVE
    local PLACEMENTS
    local AToggleOutput
    TOGGLE_ACTIVE=0
    PLACEMENTS=0
    if [ -n "$PROPER_NAME" ]; then # if name is NOT empty.
        outfile="$DESKTOP_LOCATION/$PROPER_NAME.desktop"
        AToggleOutput="$Program_Atoggle "
        if [ "$TOGGLE" == "TRUE" ]; then
            TOGGLE_ACTIVE=1
        fi
        if [ "$ONE_INSTANCE" == "TRUE" ]; then
            AToggleOutput+="-n "
            TOGGLE_ACTIVE=1
        fi
        if [ "$TURN_OFF" == "TRUE" ]; then
            AToggleOutput+="-k "
            TOGGLE_ACTIVE=1
        fi
        if [ "$TOGGLE_ACTIVE" -eq 0 ]; then
            AToggleOutput+="-N "

        fi
        if [ "$START_ON_TOP" == "TRUE" ]; then
            AToggleOutput+="-O "
            PLACEMENTS=1
        fi
        if [ "$START_BELOW_OTHERS" == "TRUE" ]; then
            AToggleOutput+="-B "
            PLACEMENTS=1
        fi
        if [ "$START_HIDDEN" == "TRUE" ]; then
            AToggleOutput+="-H "
            PLACEMENTS=1
        fi
        if [ "$START_FULLSCREEN" == "TRUE" ]; then
            AToggleOutput+="-F "
            PLACEMENTS=1
        fi
        if [ "$START_STICKY" == "TRUE" ]; then
            AToggleOutput+="-Y "
            PLACEMENTS=1
        fi
        if [ "$TOGGLE_ACTIVE" -eq 0 ] && [ "$PLACEMENTS" -eq 0 ] ; then
            AToggleOutput="$COMMAND"
        else
            AToggleOutput+="-p \"$COMMAND\" "
        fi

        echo "AToggleOutput: $AToggleOutput"
        
        # OK now lets create the output
        output="[Desktop Entry]\n"
        output+="Version=1.0\n"
        output+="Type=Application\n"
        output+="Name=$PROPER_NAME\n"
        output+="COMMENT=$COMMENT\n"
        output+="Exec=$AToggleOutput\n"
        output+="Icon=$ICON_LOCATION\n"
        output+="Path=$WORKING_DIR\n"
        if [ "$RUN_IN_TERMINAL" == "TRUE" ]; then
            output+="Terminal=true\n"
        else
            output+="Terminal=false\n"
        fi
        if [ "$USE_START_UP_NOTIFICATION" == "TRUE" ]; then
            output+="StartupNotify=true\n"
        else
            output+="StartupNotify=false\n"
        fi
        printf "%b\n" "****************** line: $LINENO"
        printf "%s\n" "$output"
        printf "%b" "$output" > "${outfile}"
        main
        echo "exiting now. line: $LINENO"
        exit
    else # if name is empty go back to main
        main
    fi
}
function main(){
    [ "$DEBUG" -eq 1 ] && printf "function main line: %i\n" "$LINENO"
    local yad_results
    local results
    local text_output
    if [ "$FAULT" -eq 1 ]; then
        Help
        exit 0   
    fi
    if [ "$SHOW_HELP" -eq 1 ]; then
        Help
        exit 0   
    fi
    if [ "$SHOW_EXAMPLES" -eq 1 ]; then
        Examples
        exit 0
    fi
    if [ "$SHOW_LICENSE" -eq 1 ]; then
        License
        exit 0
    fi
    yad_results=$($Application_Yad \
            --form \
            --window-icon="$IconLocation" \
            --title "$ProgramsNameProper" \
            --width="350" \
            --center \
            --field="Name: " "$PROPER_NAME" \
            --field="COMMENT: " "$COMMENT"\
            --field="Command: " "$COMMAND"\
            --field="Working Directory: " "$WORKING_DIR" \
            --field="Icon: " "$ICON_LOCATION"\
            --field="Use startup notification:CHK" "$USE_START_UP_NOTIFICATION" \
            --field="Run in Terminal:CHK" "$RUN_IN_TERMINAL" \
            --field="Toggle:CHK" "$TOGGLE" \
            --field="One Instance Only:CHK" "$ONE_INSTANCE" \
            --field="Turn Off:CHK" "$TURN_OFF" \
            --field="Start: Always On Top:CHK" "$START_ON_TOP" \
            --field="Start: Always Below Other Windows:CHK" "$START_BELOW_OTHERS" \
            --field="Start: Minimized:CHK" "$START_HIDDEN" \
            --field="Start: Full Screen:CHK" "$START_FULLSCREEN" \
            --field="Start: Sticky, display on all Windows:CHK" "$START_STICKY" \
            --button="Help!gtk-help:3" \
            --button="Main Window!gtk-main:2" \
            --button="Close!gtk-close:1" \
            --button="Create!gtk-ok:0" \
            )
    results=$?
    case $results in
        0) # Save
            SaveToDesktop "$yad_results"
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
        SHOW_EXAMPLES=1
        ;;
    h) # help
        SHOW_HELP=1
        ;;
    l) # license
        SHOW_LICENSE=1
        ;;
#     i) # keycode
#         EXAMPLE_INPUT="${OPTARG}"
#         ;;
    :) # If expected argument omitted:
        printf "Error: -%s requires an argument." "${OPTARG}"
        FAULT=1
        ;;
    \?) # Invalid option
        printf "Invalid Option."
        FAULT=1
        ;;
    esac
done 
# if [ "$AmountOfParams" -eq 0 ]; then
#     [ "$DEBUG" -eq 1 ] && printf "There where zero command line arguments given line: %i\n" "$LINENO"
#     Help
#     exit 1;
# fi
main
# EOF
