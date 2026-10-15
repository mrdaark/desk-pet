FROM espressif/idf:v5.5.5
WORKDIR /project
# Mount project sources at /project; image already contains the compiler.
ENTRYPOINT ["/opt/esp/entrypoint.sh"]
CMD ["idf.py", "build"]
