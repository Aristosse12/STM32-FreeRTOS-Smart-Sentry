import cv2
import numpy as np
import pandas as pd
from deepface import DeepFace
import serial
from datetime import datetime
import time 

port = serial.Serial(port = "COM3", baudrate = 115200, timeout = 1)

camera = cv2.VideoCapture(0, cv2.CAP_DSHOW)
ret, frame = camera.read()
if not ret :
    exit()

proprietaire = cv2.imread("proprietaire.png")
if proprietaire is None :
    exit()

hauteur, largeur, _ = frame.shape
detecteur = cv2.CascadeClassifier(cv2.data.haarcascades + "haarcascade_frontalface_default.xml")

codec = cv2.VideoWriter_fourcc(* 'XVID')
enregistreur = cv2.VideoWriter("smart_sentry.avi", codec, 20.0, (largeur, hauteur))

gris_precedent = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
gris_precedent = cv2.GaussianBlur(gris_precedent, (21, 21), 0)

journal = []
etat = "N"
i = 1

dernier_evenement = time.time()

while(1) :
    ret, frame = camera.read()
    if not ret :
        break

    gris = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
    gris_flou = cv2.GaussianBlur(gris, (21,21), 0)

    diff = cv2.absdiff(gris_precedent, gris_flou)
    _, seuil = cv2.threshold(diff, 25, 255, cv2.THRESH_BINARY)
    pixels_bouges = cv2.countNonZero(seuil)

    gris_precedent = gris_flou

    visages = detecteur.detectMultiScale(gris, scaleFactor = 1.1, minNeighbors = 8)

    if len(visages) > 0 : 
        dernier_evenement = time.time()

        for (x, y, l, h) in visages : 
            visage_cam = frame[y : y + h, x : x + l]
            cv2.rectangle(frame, (x,y), (x + l, y + h), (0,0,255), 2) 

            verif = DeepFace.verify(img1_path=proprietaire, img2_path=visage_cam, model_name="SFace", enforce_detection=False)

            if verif["distance"] < 0.35 :
                if etat != "P" :
                    port.write(b"P\n")
                    etat = "P"

                cv2.rectangle(frame, (x,y), (x+l,y+h), (0,255,0), 3) 
                cv2.putText(frame, f"PROPRIETAIRE", (x,y-10), cv2.FONT_HERSHEY_SIMPLEX, 0.9, (0,255,0), 2)
                
            else :
                if etat != "A" :
                    port.write(b"A\n")
                    etat = "A"

                    instant = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
                    journal.append({"INTRUSION":i, "Date_Heure" : instant, "Score" : round(verif["distance"], 2)})    
                    i += 1

                cv2.rectangle(frame, (x,y), (x+l, y+h), (0,0,255), 2)
                cv2.putText(frame, f"{verif['distance'] : .2f}", (x, y+h+25), cv2.FONT_HERSHEY_SIMPLEX, 0.9, (0,255,0), 2)
                cv2.putText(frame, f"INTRUS - ALARME", (x,y), cv2.FONT_HERSHEY_SIMPLEX, 0.9, (0, 0, 255), 2)
                cv2.putText(frame, f"REC", (largeur - 100, 40), cv2.FONT_HERSHEY_SIMPLEX, 0.7,(0,0,255), 2)
                enregistreur.write(frame)

    elif pixels_bouges > 5000 :
        dernier_evenement = time.time()

        if etat != "A" :
            port.write(b"A\n")
            etat = "A"

            instant = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
            journal.append({"INTRUSION":i, "Date_Heure" : instant, "Score" :"MOUVEMENT_MASQUE"})    
            i += 1

        cv2.putText(frame, f"INTRUS MASQUE - MOUVEMENT !", (20,40), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 0, 255), 2)
        cv2.putText(frame, f"REC", (largeur - 100, 40), cv2.FONT_HERSHEY_SIMPLEX, 0.7,(0,0,255), 2)
        enregistreur.write(frame)

    else :
        if etat != "N" and (time.time() - dernier_evenement > 3.0) :
            port.write(b"N\n")
            etat = "N"

    if port.in_waiting > 0:
        ligne_recue = port.readline().decode('utf-8').strip()
        if ligne_recue:
            print("[STM32] ->", ligne_recue)
            
            if "mode = ALERTE" in ligne_recue:
                etat = "A"
            elif "mode = PAUSE" in ligne_recue:
                etat = "P"
            elif "mode = NORMAL" in ligne_recue:
                etat = "N"

    cv2.imshow("Camera", frame)
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

if len(journal) > 0 :
    pd.DataFrame(journal).to_csv("journal_securite.csv", index = False)

enregistreur.release()
port.close()
camera.release()
cv2.destroyAllWindows()  

        




