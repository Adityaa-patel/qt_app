AI GENERATED BS, NOW I AM TRYING TO UNDERSTAND WTF IS GOING ON AND WORK ON IT ONE MY OWN 

THIS REPO IS HERE ONLY FOR FREE DEEPWIKI






# CS2Demoo

CS2Demoo is a professional-grade CS2 (Counter-Strike 2) replay viewer and advanced analytics engine built with C++/Qt and Python.

## Features
- **Advanced Match Analytics**: Implements a complete sabermetrics pipeline to measure economy-adjusted K-Pts, Round Swing ($\Delta P$), and Survival Ratings.
- **Demo Parsing**: Leverages `demoparser2` in Python to extract highly granular, frame-by-frame data directly from `.dem` files.
- **Interactive Qt UI**: Provides a timeline, player statistics, and custom map rendering interfaces directly from SQLite match data.

## Getting Started

### Prerequisites
- CMake (3.14+)
- Qt 6 (or Qt 5 depending on your environment)
- Python 3.8+

### Setup
1. Clone the repository
2. Install Python dependencies:
   ```bash
   pip install pandas demoparser2
   ```
3. Build the Qt application:
   ```bash
   mkdir build && cd build
   cmake ..
   make -j4
   ```
4. Place your `.dem` files into the `demos/` directory.

### Running
Launch the compiled binary from the `build` directory:
```bash
./CS2Demoo
```
The application will automatically call the Python demo parser to parse any new matches, load the extracted data into SQLite, and render the analytics dashboard.
