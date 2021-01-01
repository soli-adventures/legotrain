#!/usr/bin/env python3
import serial
import sys
import os
import os.path
import re
from gtts import gTTS

DEBUG = False
DEBUG1 = False
CANTONESE_ANNOUNCEMENTS = True
CHINESE_ANNOUNCEMENTS = True
ENGLISH_ANNOUNCEMENTS = True
EXTENDED_ANNOUNCEMENTS = True
BASE_DIR = "/home/pi/PROJECTS/ARDUINO/TRAIN_STN_VOICE/KCZOO"
SOUND_DIR = "/home/pi/PROJECTS/ARDUINO/TRAIN_STN_VOICE/KCZOO/ANNOUNCEMENTS"
CANTONESE_DIR = "/home/pi/PROJECTS/ARDUINO/TRAIN_STN_VOICE/KCZOO/ANNOUNCEMENTS/CANTONESE"
CHINESE_DIR = "/home/pi/PROJECTS/ARDUINO/TRAIN_STN_VOICE/KCZOO/ANNOUNCEMENTS/CHINESE"
CHIME_FILE = "/home/pi/PROJECTS/ARDUINO/TRAIN_STN_VOICE/KCZOO/ANNOUNCEMENTS/chime2.mp3"


def playChime(file):
    command1 = ("omxplayer --vol -602 " + file)
    if DEBUG:
        print(command1)
    os.system(command1)
    
def playAnnouncement (file):
    command2 = ("omxplayer " + SOUND_DIR + "/" + file)
    if DEBUG:
        print(command2)

    os.system(command2)

def chineseAnnouncement (cz_file):
    command = ("omxplayer " + CHINESE_DIR + "/" + cz_file)
    os.system(command)
    
def cantoneseAnnouncement (yue_file):
    command = ("omxplayer " + CANTONESE_DIR + "/" + yue_file)
    os.system(command)
    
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
    else:
        file = (route + "_" + routeType + "_" + routeName + "_" + platform + ".mp3")
        tw_file = (route + "_" + routeType + "_" + routeName + "_" + platform + "_zh-tw" + ".mp3")
        yue_file = (route + "_" + routeType + "_" + routeName + "_" + platform + "_zh-yue" + ".mp3")
        
    if DEBUG:
        print("Train Info:")
        print(route)
        print(routeType)
        print(routeName)
        print(platform)
        print("\n")
        print(file)
        
    playChime(CHIME_FILE)
        
    if CANTONESE_ANNOUNCEMENTS:
        if bool(re.search(r"0",route)) is False:
            LookForCantoneseFile = CANTONESE_DIR + "/" + yue_file
            print(LookForCantoneseFile)
            if os.path.isfile(LookForCantoneseFile):
                cantoneseAnnouncement(yue_file)
            
    if CHINESE_ANNOUNCEMENTS:
        if bool(re.search(r"0",route)) is False:
            LookForChineseFile = CHINESE_DIR + "/" + tw_file
            print(LookForChineseFile)
            if os.path.isfile(LookForChineseFile):
                chineseAnnouncement(tw_file)
        
    if ENGLISH_ANNOUNCEMENTS:
        LookForFile = SOUND_DIR + "/" + file
        if os.path.isfile(LookForFile):
            playAnnouncement(file)
                
            if EXTENDED_ANNOUNCEMENTS:
                if re.search(r"Market",routeName):
                    ext_file = "market_service.mp3"
                elif re.search(r"Sunrise",routeName):
                    ext_file = "sunrise_service.mp3"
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
                Message = routeMessage + "is now boarding on platform" + platformMessage
            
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
  
