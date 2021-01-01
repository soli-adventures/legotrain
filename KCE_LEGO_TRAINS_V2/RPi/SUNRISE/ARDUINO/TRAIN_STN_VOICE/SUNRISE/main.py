#!/usr/bin/env python3
import serial
import sys
import os
import os.path
import re
from gtts import gTTS

DEBUG = False
DEBUG0 = True
DEBUG1 = True 
EXTENDED_ANNOUNCEMENTS = True
BASE_DIR = "/home/pi/PROJECTS/ARDUINO/TRAIN_STN_VOICE/SUNRISE"
SOUND_DIR = "/home/pi/PROJECTS/ARDUINO/TRAIN_STN_VOICE/SUNRISE/ANNOUNCEMENTS"
CHIME_FILE = "/home/pi/PROJECTS/ARDUINO/TRAIN_STN_VOICE/SUNRISE/ANNOUNCEMENTS/chime2.mp3"

def playAnnouncement (file):
    command1 = ("omxplayer --vol -602 " + CHIME_FILE)
    if DEBUG:
        print(command1)
    os.system(command1)
    command2 = ("omxplayer " + SOUND_DIR + "/" + file)
    if DEBUG:
        print(command2)

    os.system(command2)

def extendedAnnouncement (file):
    command = ("omxplayer " + SOUND_DIR + "/" + file)
    os.system(command)
    

def processLine (line):
    goToDepot = False
    
    train_info = re.split(':',line)
    if DEBUG:
      print(train_info)
    
    route = train_info[1]
    routeType = train_info[2]
    routeType = re.sub(' ','',routeType)
    routeType = re.sub('/','',routeType)
    routeName = train_info[3]
    routeName = re.sub(' ','',routeName)
    routeName = re.sub('/','',routeName)
    platform = train_info[4]
    
    if re.search(r"0",route):
        file = ("Not_In_Service.mp3")
    elif re.search(r"6",route):
        file = ("6_Roblox.mp3")
    else:
        file = (route + "_" + routeType + "_" + routeName + "_" + platform + ".mp3")
        
    if DEBUG0:
        print("Train Info:")
        print(route)
        print(routeType)
        print(routeName)
        print(platform)
        print("\n")
        print(file)
        
    LookForFile = SOUND_DIR + "/" + file
    if os.path.isfile(LookForFile):
        playAnnouncement(file)
        
        if EXTENDED_ANNOUNCEMENTS is True:
            if re.search(r"Express",routeType) and (r"Market",routeName):
                ext_file = "express_market_service.mp3"
            elif re.search(r"Market",routeName):
                ext_file = "market_service.mp3"
            elif re.search(r"KCZoo",routeName):
                ext_file = "kczoo_service.mp3"
            elif re.search(r"DwtnLoop",routeType):
                ext_file = "dwtnloop_service.mp3"
            elif re.search(r"DubPleasn",routeName):
                ext_file = "dubpleas_only.mp3"
            elif re.search(r"RTAirport",routName):
                ext_file = "rtairport_only.mp3"
            elif re.search(r"Pier39",routeName):
                ext_file = "pier39_service.mp3"
            else:
                ext_file = "great_ride_KCE.mp3"
            extendedAnnouncement(ext_file)
        
    else:
        print("File not found. Please be patient... creating file")
        routeMessage = "Line" + route + ". "
        
        if re.search(r"Connector",routeType) or re.search(r"Limited",routeType) \
           or re.search(r"Express",routeType):
            routeTypeMessage = routeType + " service to"
        elif re.search(r"Onlyto...",routeType) or re.search(r"To",routeType) \
           or re.search(r"To:",routeType):
            routeTypeMessage = "only going to"
        elif re.search(r"LocalTo",routeType) or re.search(r"LocalTo:",routeType):
            routeTypeMessage = "with local service to"
        elif re.search(r"ShortTurn",routeType):
            routeTypeMessage = "will short turn at"
        elif re.search(r"OnDetour",routeType):
            routeTypeMessage = "on detour to"
        elif re.search(r"Via",routeType):
            routeTypeMessage = "going via"
        elif re.search(r"Empty",routeType):
            routeTypeMessage = "with service to"
        elif re.search(r"Winter",routeType):
            routeTypeMessage = "going to Winter"
        elif re.search(r"Special",routeType) and re.search(r"Service",routeName):
            routeTypeMessage = "Special"
        elif re.search(r"Special",routeType):
            routeTypeMessage = "Special service to"
        elif re.search(r"Depotvia",routeType):
            routeTypeMessage = "going to depot via"
            goToDepot = True
        elif re.search(r"KCDepotv",routeType):
            routeTypeMessage = "going to Kelvin City depot via"
            goToDepot = True
        elif re.search(r"MKDepotv",routeType):
            routeTypeMessage = "going to Market depot via"
            goToDepot = True
        elif re.search(r"SUDepotv",routeType):
            routeTypeMessage = "going to Sunrise depot via"
            goToDepot = True
        else:
            routeTypeMessage = "with serivce to"
            
        
        if re.search(r"DubPleasn",routeName):
            routeName = "Dublin Pleasanton"
        elif re.search(r"RTAirport",routeName):
            routeName = "Race Track Airport"
        elif re.search(r"Pier39",routeName):
            routeName = "Pier 39"
        elif re.search(r"HongKong",routeName):
            routeName = "Hong Kong"
        elif re.search(r"KelvinCity",routeName):
            routeName = "Kelvin City"
        elif re.search(r"KCZoo",routeName):
            routeName = "K C Zoo"
        elif re.search(r"LegoCity",routeName):
            routeName = "Lego City"
        elif re.search(r"NorthPole",routeName):
            routeName = "North Pole"
            
        
        routeNameMessage = " " + routeName + " is arriving on platform"
        if goToDepot is True:
            platformMessage = " " + platform + ". " + "Last station is at " + routeName + \
              ". " + "After that, the train will go out of service. " + "Please get ready to board."
        else:
            platformMessage = " " + platform + ". " + "Please get ready to board."
        
        
        if re.search(r"Empty",routeType) and re.search(r"Empty",routeName):
            Message = routeMessage + "is arrving on platform" + platformMessage
        
        Message = routeMessage + routeTypeMessage + routeNameMessage + platformMessage
        
        if DEBUG:
            print(Message)
        tts = gTTS(Message)
        fileToBeSaved = SOUND_DIR + "/" + file
        tts.save(fileToBeSaved)
        playAnnouncement(file)


if __name__ == '__main__':
    ser = serial.Serial('/dev/ttyACM0', 9600, timeout=1)
    ser.flush()

    while True:
        try:
            if ser.in_waiting > 0:
                line = ser.readline().decode('utf-8').rstrip()
                if re.search(r"RPi",line):
                   processLine(line)
                if DEBUG1:
                   print(line)
        except KeyboardInterrupt:
            print("Interruipt received, exiting program...")
            exit()
          
