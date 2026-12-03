import sqlite3
import folium



con = sqlite3.connect("test_deadnet_clean.db")
map = folium.Map(location=[60.0 , 62.0], zoom_start=5)





cursor = con.cursor()

table_measurements = cursor.execute("SELECT latitude , longitude , status FROM measurements")
table_measurements = table_measurements.fetchall()


for i in table_measurements:
    for_folium = (i[0] , i[1])
    marker_color = i[2]
    
    
    
    if marker_color == "success":
        marker_color =  "green"
    elif marker_color == "no_connection":
        marker_color = "red"
    elif marker_color == "test_error":
        marker_color = "orange"
       
    marker_icon = folium.Icon(color=marker_color)
    folium.Marker(location=for_folium , icon=marker_icon).add_to(map)
    print("=== измерение ===")
    print(f"широта - {i[0]}\nдолгота - {i[1]}\nстатус - {i[2]}")

map.save("/mnt/hdd500/Projects/dead.net/python/tools/deadnetTEST_map_3000_demon.html")
con.close()
