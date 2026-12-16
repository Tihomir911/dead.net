import sqlite3
from pathlib import Path
import sys

print("DEAD.NET ANALYSIS")

connect = Path(__file__).resolve().parent
database = connect / "test_deadnet_v2.db"

if database.is_file():
    try:
        con = sqlite3.connect(database)
    except sqlite3.Error:
        print("база данных не найдена")
        sys.exit(1)
else:
    print("базы данных не  существует")
    sys.exit(1)

cursor = con.cursor()

measurements_total = cursor.execute("SELECT COUNT (*) FROM measurements")
measurements_total = measurements_total.fetchone()[0]

print("==== ИЗМЕРЕНИЯ ====")
print(f"всего измерений - {measurements_total}")



print("\n==== СОЕДИНЕНИЯ ====")

succes_measurements = cursor.execute("SELECT COUNT (*) FROM measurements WHERE status =  'success'")
succes_measurements = succes_measurements.fetchone()[0]
print(f"успешные измерения - {succes_measurements}")

errors_measurements = cursor.execute("SELECT COUNT (*) FROM measurements WHERE status = 'error'")
errors_measurements = errors_measurements.fetchone()[0]
print(f"без соединения - {errors_measurements}")

if measurements_total > 0:
    precent_succes = round(succes_measurements / measurements_total * 100 , 2 )
    precent_error = round(errors_measurements / measurements_total * 100 , 2)
    print(f"процент соединений с интернетом - {precent_succes} %")
    print(f"процент соединений без интернета - {precent_error} %")
else:
    print("измерения отсутсвуют")


print("\n=== СРЕДНИЕ ЗНАЧЕНИЯ СОЕДИНЕНИЯ ===")
loading_speed = cursor.execute("SELECT AVG(download_mbps) FROM measurements")
loading_speed = loading_speed.fetchone()[0]

if loading_speed is None:
    print("нет данных")
else:
    loading_speed = round(loading_speed , 2)
    print(f"средняя скорость загрузки - {loading_speed} Mbps")

ping_measurements = cursor.execute("SELECT AVG(ping_ms) FROM measurements")
ping_measurements = ping_measurements.fetchone()[0]

if ping_measurements is None:
    print("нет данных")
else:
    ping_measurements = round(ping_measurements , 2)
    print(f"средний пинг - {ping_measurements} ms")

upload_measurements = cursor.execute("SELECT AVG(upload_mbps) FROM measurements ")
upload_measurements = upload_measurements.fetchone()[0]

if upload_measurements is None:
    print("нет данных")
else:
    upload_measurements = round(upload_measurements , 2)
    print(f"\nсредняя скорость отдачи - {upload_measurements} Mbps")

jitter_measurements = cursor.execute("SELECT AVG(jitter_ms) FROM measurements")
jitter_measurements = jitter_measurements.fetchone()[0]

if jitter_measurements is None:
    print("нет данных")
else:
    jitter_measurements = round(jitter_measurements , 2)
    print(f"средний джиттер - {jitter_measurements} ms")


pack_loss_measurements = cursor.execute ("SELECT AVG(packet_loss_percent) FROM measurements")
pack_loss_measurements = pack_loss_measurements.fetchone()[0]


print("\n === МИНИМАЛЬНЫЕ И МАКСИМАЛЬНЫЕ ЗНАЧЕНИЯ ===")

max_speed_download = cursor.execute("SELECT MAX(download_mbps) FROM measurements")
max_speed_download = max_speed_download.fetchone()[0]

min_speed_download = cursor.execute("SELECT MIN(download_mbps) FROM measurements")
min_speed_download = min_speed_download.fetchone()[0]

max_speed_upload = cursor.execute("SELECT MAX(upload_mbps) FROM measurements")
max_speed_upload = max_speed_upload.fetchone()[0]

min_speed_upload = cursor.execute("SELECT MIN(upload_mbps) FROM measurements")
min_speed_upload = min_speed_upload.fetchone()[0]

max_ping = cursor.execute("SELECT MAX(ping_ms) FROM measurements")
max_ping = max_ping.fetchone()[0]

min_ping = cursor.execute("SELECT MIN(ping_ms) FROM measurements")
min_ping = min_ping.fetchone()[0]

print("\n === donwload === ")
print(f"максимальная скорость загрузки - {max_speed_download} mbps")
print(f"минимальная скорость загрузки - {min_speed_download} mbps")

print("\n === upload ===")
print(f"максимальная скорость отдачи - {max_speed_upload} mbps")
print(f"минимальная скорость отдачи - {min_speed_upload} mbps")

print("\n === ping ===")
print(f"максимальный пинг - {max_ping} ms")
print(f"минимальный пинг - {min_ping} ms")

if pack_loss_measurements is None:
    print("нет данных")
else:
    pack_loss_measurements = round(pack_loss_measurements , 2)
    print(f"средние потери пакетов - {pack_loss_measurements} %")

print("\n=== СТАТИСТИКА ПО ДАТАМ ===")

days_measurements = cursor.execute("SELECT session_date , AVG (download_mbps) , AVG(upload_mbps), SUM (CASE WHEN status = 'error' THEN 1 ELSE 0 END) , COUNT(*) FROM measurements JOIN daily_sessions ON measurements.session_id = daily_sessions.id GROUP BY session_date")

days_measurements = days_measurements.fetchall()


for i in days_measurements:
    print(f"\n{i[0]} - {i[4]} измерений")
    print(f"без соединения- {i[3]} измерений")
    if i[1] is None:
        print("нет данных")
        
    elif i[2] is None:
        print("нет данных")

       
    
    else:
        avg_download_speeed = round(i[1], 2)
        avg_upload_speed = round(i[2] , 2 )
        
        print(f"средняя скорость соединения - {avg_download_speeed} Mbps\nсредняя скорость отдачи - {avg_upload_speed}Mbps")

print("\n === СТАТИСТИКА ПО ТИПАМ ПОДКЛЮЧЕНИЯ ===")


total_measurements = cursor.execute("SELECT connection_type, COUNT(*) , SUM(CASE WHEN status = 'success' THEN 1 ELSE 0 END) , SUM(CASE WHEN status = 'error'  THEN 1 ELSE 0 END) , AVG(download_mbps) , AVG(upload_mbps) , AVG(ping_ms) FROM measurements GROUP BY connection_type ")
total_measurements = total_measurements.fetchall()


for i in total_measurements:
    if total_measurements is None:
        print(" *измерения не найдены* ")
    else:
        formula_precent = round(i[2] / i[1] * 100 , 2)

        print(f"\n === {i[0]} ===")
        print(f"всего измерений - {i[1]}")    
        print(f"успешных измерений - {i[2]}")
        print(f"ошибок - {i[3]}")
        print(f"процент успешных - {formula_precent}%")
        print(f"средняя загрузка - {round(i[4] , 1)} mbps")
        print(f"средняя отдача - {round(i[5] , 1)} mbps")
        print(f"средний пинг - {round(i[6] , 1)} ms")
    
con.close()


#DEAD.NET ANALYSIS
#==== ИЗМЕРЕНИЯ ====
#всего измерений - 300
#успешные измерения - 112

#==== СОЕДИНЕНИЯ ====
#без соединения - 94
#с ошибками - 94

#=== СРЕДНИЕ ЗНАЧЕНИЯ СОЕДИНЕНИЯ ===
#средняя скорость загрузки - 24.2 Mbps
#средний пинг - 15.07 ms

#средняя скорость отдачи - 14.72 Mbps
#средний джиттер - 14.74 ms
#средние потери пакетов - 2.47 %

#=== СТАТИСТИКА ПО ДАТАМ ===

#2026-11-30 - 200 измерений
#без соединения- 61 измерений
#средняя скорость соединения - 25.16 Mbps
#средняя скорость отдачи - 14.6Mbps

#2026-12-02 - 100 измерений
#без соединения- 33 измерений
#средняя скорость соединения - 22.08 Mbps
#средняя скорость отдачи - 15.01Mbps 