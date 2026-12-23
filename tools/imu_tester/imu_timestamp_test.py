'''

'''
import matplotlib
import matplotlib.pyplot as plt
import numpy as np


class ImuTimeStampTester:
  def __init__(self, logName):
        self.logName = logName
 
  def run(self):
  # parse the output of "ros2 topic echo" and search for timestamps
    with open(self.logName, "r") as f:
      data = f.readlines()

    state = 0
    secVal = 0.000;
    nanoVal = 0.0

    timestamps = np.zeros(1)
    firstTime = True
    for line in data:
        words = line.split()
        for word in words:
            if (state == 1):
                secVal = float(word)
                state = 2
            if (state == 3):
                nanoVal = float(word)
                timeStampVal = secVal + 1E-9 * nanoVal
                print("Timestamp: {timestamp}".format(timestamp=timeStampVal))
                if (firstTime):
                    firstTime = False
                    timestamps[0] = timeStampVal
                else:
                    timestamps = np.append(timestamps, timeStampVal)
                state = 0

            if (word == 'sec:'):
             state = 1

            if (word == 'nanosec:'):
             state = 3
        print(words)

    # now we can analyse and plot the result

    deltaT = timestamps[1:] - timestamps[:-1]
    X = np.arange(0, timestamps.size, 1)

    ax = plt.gca()
    plt.ylabel('time difference t(x)-t(x-1)')
    plt.xlabel('relative message index x')
    plt.title('IMU timestamp differences')
    ax.grid(which='major', axis='both', linestyle='--')

    for i in range(0, deltaT.size - 1):
      if deltaT[i] > np.mean(deltaT) + 2 * np.std(deltaT):
           print('ERROR INDEX:' + str(i) + ' Timestamp[INDEX-1]:' + str(timestamps[i]) + ' Timestamp[INDEX]:' + str(
                  timestamps[i + 1]))
    plt.plot(deltaT)
    plt.show()
    plt.savefig('imutimestampsmu+2sigma.png', dpi=300)


if __name__ == "__main__":
    filename = "/tmp/imu.txt"  # create such a file by running "ros2 topic echo /imu > /tmp/imu.txt" for about 10 sec.

    imuTest = ImuTimeStampTester(filename)
    imuTest.run()
