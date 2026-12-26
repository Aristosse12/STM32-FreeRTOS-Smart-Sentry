import cv2
import numpy as np
import pandas as pd
from deepface import DeepFace
import serial
from datetime import datetime
import time

port = serial.Serial(port="COM3", baudrate=115200, timeout=1)

camera = cv2.VideoCapture(0, cv2.CAP_DSHOW)
ret, frame = camera.read()
if not ret:
    exit()

proprietaire = cv2.imread("proprietaire.png")
if proprietaire is None:
    exit()

proprietaire = cv2.resize(proprietaire, (300, 300))

hauteur, largeur, _ = frame.shape
detecteur = cv2.CascadeClassifier(cv2.data.haarcascades + "haarcascade_frontalface_default.xml")

codec = cv2.VideoWriter_fourcc(*'XVID')
enregistreur = cv2.VideoWriter("smart_sentry.avi", codec, 20.0, (largeur, hauteur))

gris_precedent = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
gris_precedent = cv2.GaussianBlur(gris_precedent, (21, 21), 0)

journal = []
etat = "N"
i = 1

compt_intrus = 0
dernier_evenement = time.time()
debut = None

while True:
    ret, frame = camera.read()
    if not ret:
        break

    gris = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
    gris_flou = cv2.GaussianBlur(gris, (21, 21), 0)

    diff = cv2.absdiff(gris_precedent, gris_flou)
    _, seuil = cv2.threshold(diff, 25, 255, cv2.THRESH_BINARY)
    pixels_bouges = cv2.countNonZero(seuil)

    gris_precedent = gris_flou

    visages = detecteur.detectMultiScale(gris, scaleFactor=1.1, minNeighbors=8)

    if len(visages) > 0:
        dernier_evenement = time.time()

        for (x, y, l, h) in visages:
            visage_cam = frame[y : y + h, x : x + l]

            verif = DeepFace.verify(img1_path=proprietaire, img2_path=visage_cam, model_name="SFace", enforce_detection=False)

            if verif["distance"] < 0.35:
                if etat != "P":
                    port.write(b"P\n")
                    etat = "P"

                compt_intrus = 0
                debut = None

                cv2.rectangle(frame, (x, y), (x + l, y + h), (0, 255, 0), 3)
                cv2.putText(frame, "PROPRIETAIRE", (x, y - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.9, (0, 255, 0), 2)

            else:
                compt_intrus += 1

                if compt_intrus >= 5:
                    if etat != "A":
                        port.write(b"A\n")
                        etat = "A"

                        instant = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
                        journal.append({"INTRUSION": i, "Date_Heure": instant, "Score": round(verif["distance"], 2)})
                        i += 1

                    cv2.rectangle(frame, (x, y), (x + l, y + h), (0, 0, 255), 3)
                    cv2.putText(frame, "INTRUS - ALARME", (x, y - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.9, (0, 0, 255), 2)
                    cv2.putText(frame, f"Score: {verif['distance']:.2f}", (x, y + h + 25), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 0, 255), 2)
                    cv2.putText(frame, "REC", (largeur - 100, 40), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 0, 255), 2)
                    enregistreur.write(frame)
                else:
                   
                    cv2.rectangle(frame, (x, y), (x + l, y + h), (0, 255, 255), 2)
                    cv2.putText(frame, "VERIFICATION...", (x, y - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 255), 2)

    elif pixels_bouges > 5000 and etat != "P":
        dernier_evenement = time.time()

        if debut is None:
            debut = time.time()

        if time.time() - debut > 3.0:
            if etat != "A":
                port.write(b"A\n")
                etat = "A"

                instant = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
                journal.append({"INTRUSION": i, "Date_Heure": instant, "Score": "MOUVEMENT_MASQUE"})
                i += 1

            cv2.putText(frame, "INTRUS MASQUE - MOUVEMENT !", (20, 40), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 0, 255), 2)
            cv2.putText(frame, "REC", (largeur - 100, 40), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 0, 255), 2)
            enregistreur.write(frame)

        else:
            compt_intrus = 0
            cv2.putText(frame, "IDENTIFICATION EN COURS...", (20, 40), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 255), 2)

    else:
        debut = None
        compt_intrus = 0
        if etat != "N" and (time.time() - dernier_evenement > 3.0):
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

    cv2.imshow("Smart Sentry", frame)
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

if len(journal) > 0:
    pd.DataFrame(journal).to_csv("journal_securite.csv", index=False)

port.write(b"N\n")

enregistreur.release()
port.close()
camera.release()
cv2.destroyAllWindows()
