import sqlite3

print("DEAD.NET ANALYSIS")
con = sqlite3.connect("test_deadnet_clean.db")

cursor = con.cursor()


measurements_total = cursor.execute("SELECT COUNT (*) FROM measurements")
measurements_total = measurements_total.fetchone()[0]

print("==== ИЗМЕРЕНИЯ ====")
print(f"всего измерений - {measurements_total}")

succes_measurements = cursor.execute("SELECT COUNT (*) FROM measurements WHERE status =  'success'")
succes_measurements = succes_measurements.fetchone()[0]
print(f"успешные измерения - {succes_measurements}")



no_connection_measurements = cursor.execute("SELECT COUNT (*) FROM measurements WHERE status = 'no_connection'")
no_connection_measurements = no_connection_measurements.fetchone()[0]
print("\n==== СОЕДИНЕНИЯ ====")
print(f"без соединения - {no_connection_measurements}")


errors_measurements = cursor.execute("SELECT COUNT (*) FROM measurements WHERE status = 'test_error'")
errors_measurements = errors_measurements.fetchone()[0]
print(f"с ошибками - {errors_measurements}")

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

if pack_loss_measurements is None:
    print("нет данных")
else:
    pack_loss_measurements = round(pack_loss_measurements , 2)
    print(f"средние потери пакетов - {pack_loss_measurements} %")

print("\n=== СТАТИСТИКА ПО ДАТАМ ===")

days_measurements = cursor.execute("SELECT session_date , AVG (download_mbps) , AVG(upload_mbps), SUM (CASE WHEN status = 'no_connection' THEN 1 ELSE 0 END) , COUNT(*) FROM measurements JOIN daily_sessions ON measurements.session_id = daily_sessions.id GROUP BY session_date")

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

con.close()