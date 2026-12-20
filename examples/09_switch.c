enum State { IDLE, RUNNING, DONE };

int main() {
    int state;
    state = RUNNING;
    switch (state) {
    case IDLE: print 0; break;
    case RUNNING: print 1; break;
    default: print 2;
    }
    return 0;
}
