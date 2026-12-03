# quick-report

A tiny C program that adds up twelve monthly sales figures and saves the summary as `sales_report.txt`.

It is a harmless demo program: it reads no other file, uses no network and changes no setting.

## Build

```
gcc -O2 -static main.c -o report.exe
```

## Run

```
report.exe <folder>     save sales_report.txt in that folder
report.exe              save it in the Output folder of an isolated runtime, if there is one
```

When there is no folder to save in, it only prints the summary and writes nothing.
After saving, it shows the file in a small window of its own (close it with the button or Esc).

## Output

```
quick-report: 12 months, total 20360, average 1696, best month 12 (2330)
saved sales_report.txt (...)
```
