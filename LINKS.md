# Links

- ST VL53L4CD datasheet:
  https://www.st.com/resource/en/datasheet/vl53l4cd.pdf

- ST VL53L4CD ULD user manual (UM2931):
  https://www.st.com/resource/en/user_manual/um2931-a-guide-to-using-the-vl53l4cd-ultra-lite-driver-uld-stmicroelectronics.pdf

- Vendored driver source adapted here:
  https://github.com/stm32duino/VL53L4CD

- Authoritative vendor documentation and API behavior references:
  STMicroelectronics datasheet and UM2931 linked above

- ST community note on very short distance practical limits:
  https://community.st.com/t5/imaging-sensors/vl53l4cd-what-is-the-minimum-measuring-distance-of-the-vl53l4cd/td-p/688887
  Summary: although the part is advertised down to 1 mm, ST notes that below about 5 cm accuracy degrades, and around 7 mm is roughly the closest distance with some usable accuracy.
