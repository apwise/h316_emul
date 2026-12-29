pipeline {
    agent any
    stages {

        stage('build') {
            steps {
                ch 'mkdir -p m4'
                sh 'autoreconf -i'
                sh 'mkdir -p build install'
                sh 'workspace=`pwd` && cd build && ../configure --prefix=${workspace}/install --enable-verif WERROR_FLAGS=-Werror'
                sh 'cd build && make'
                sh 'cd build && make install'
            }
        }
        
        stage('test') {
            steps {
                sh 'cd tests/VT && ./VT.sh'
            }
        }
    }
    post {
        always {
            junit 'results/*.xml'
        }
    }
}
