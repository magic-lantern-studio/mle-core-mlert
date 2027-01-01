/**
 * MleTask.java
 * Created on September 18, 2000, 4:17 PM
 */

// COPYRIGHT_BEGIN
//
//  Copyright (C) 2000-2007  Wizzer Works
//
//  Wizzer Works makes available all content in this file ("Content").
//  Unless otherwise indicated below, the Content is provided to you
//  under the terms and conditions of the Common Public License Version 1.0
//  ("CPL"). A copy of the CPL is available at
//
//      http://opensource.org/licenses/cpl1.0.php
//
//  For purposes of the CPL, "Program" will mean the Content.
//
//  For information concerning this Makefile, contact Mark S. Millard,
//  of Wizzer Works at msm@wizzerworks.com.
//
//  More information concerning Wizzer Works may be found at
//
//      http://www.wizzerworks.com
//
// COPYRIGHT_END

// Declare package.
package com.wizzer.mle.runtime.scheduler;

// Import standard Java packages.
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.SynchronousQueue;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;

/**
 * <code>MleTask</code> is a class that manages a named unit of execution.
 * <p>
 * MleTask encapsulates an autonamous action for the Magic Lantern scheduler,
 * <code>MleScheduler</code>. By default, the task will
 * run in a synchronous manner. However, the task may be run asynchronously using the
 * <code>java.lang.Thread</code> class.
 * </p><p>
 * A task does not need a phase or a scheduler. Any code may call
 * <code>invoke</code>, and then <code>waitUntilDone</code> to wait for it.
 * </p>
 *
 * @see MlePhase
 * @see MleScheduler
 *
 * @author  Mark S. Millard
 * @version 1.0
 */
public class MleTask extends Object
{
    // The runnable object.
    private Runnable m_task;
    // The name of the task.
    private String m_name = null;
    // Opened when the latest invocation has ended; null before the first one.
    private volatile CountDownLatch m_done = null;
    // What ended the latest invocation early, or null.
    private volatile Throwable m_exception = null;

    // The threads that execute the tasks. They are reused, because starting a
    // thread for each task in each frame is expensive. An idle thread ends
    // after a second, so that it does not keep the title from exiting.
    private static final ExecutorService g_threads = new ThreadPoolExecutor(
        0,Integer.MAX_VALUE,1,TimeUnit.SECONDS,new SynchronousQueue<Runnable>());
    
    // A flag indicating whether to use a thread or not upon invokation;
    private boolean m_useThread = false;


    // Hide the default consructor.
    private MleTask() {}

    /**
     * Creates a new MleTask with a reference
     * to the specified Runnable, <i>task</i>.
     *
     * @param task An instance of a Runnable object.
     *
     * @see java.lang.Runnable
     */
    public MleTask(Runnable task)
    {
        m_task = task;
    }

    /**
     * Creates a new MleTask with the specified <i>name</i> and a reference
     * to the specified Runnable, <i>task</i>.
     *
     * @param task An instance of a Runnable object.
     * @param name The name of the task; an instance of String.
     *
     * @see java.lang.Runnable
     * @see java.lang.String
     */
    public MleTask(Runnable task, String name)
    {
        m_task = task;
        m_name = name;
    }

    /**
     * Retrieves the name of this task.
     *
     * @return The name of the task as a String.
     *
     * @see java.lang.String
     */
    public String getName()
    {
        return m_name;
    }
    
    /**
     * Executes the task, with the Runnable specified during construction. If
     * <code>useThread(true)</code> was called, the task runs on a thread of
     * its own and this method does not wait for it. Otherwise the task has
     * ended when this method returns.
     * It may be called by any code, not only by a phase.
     *
     * @see #waitUntilDone()
     */
    public void invoke()
    {
        final boolean threaded = m_useThread;
        final CountDownLatch done = new CountDownLatch(1);
        m_exception = null;
        m_done = done;

        Runnable invocation = new Runnable()
        {
            public void run()
            {
                // The thread is reused: always set the name.
                if (threaded)
                    Thread.currentThread().setName((m_name != null) ? m_name : "MleTask");
                try
                {
                    if (m_task != null)
                        m_task.run();
                } catch (RuntimeException ex)
                {
                    m_exception = ex;
                    throw ex;
                } catch (Error ex)
                {
                    m_exception = ex;
                    throw ex;
                } finally
                {
                    done.countDown();
                }
            }
        };

        if (threaded)
        {
        	// Run asynchronously.
            boolean started = false;
            try
            {
                g_threads.execute(invocation);
                started = true;
            } finally
            {
                // Nobody is to wait for a task that could not be started.
                if (! started)
                    done.countDown();
            }
        } else
        {
        	// Run synchronously.
        	invocation.run();
        }
    }
    
    /**
     * Checks if this task is still running.
     *
     * @return A boolean indicating whether the task is still running.
     * If the task is running, <b>true</b> is returned;
     * otherwise, <b>false</b> will be returned.
     */
    public boolean isRunning()
    {
        CountDownLatch done = m_done;
        return (done != null) && (done.getCount() > 0);
    }

    /**
     * Waits until the latest invocation of this task has ended. Returns at
     * once if the task is not running. A task must not wait for itself.
     * <p>
     * If the calling thread is interrupted, it goes on waiting, and is still
     * marked as interrupted when this method returns.
     * </p>
     */
    public void waitUntilDone()
    {
        CountDownLatch done = m_done;
        if (done == null)
            return;

        boolean interrupted = false;
        while (true)
        {
            try
            {
                done.await();
                break;
            } catch (InterruptedException ex)
            {
                interrupted = true;
            }
        }
        if (interrupted)
            Thread.currentThread().interrupt();
    }

    /**
     * Gets the exception that ended the latest invocation of this task.
     *
     * @return The exception is returned, or <b>null</b> if the task ended
     * normally, is still running or was not invoked.
     */
    public Throwable getException()
    {
        return m_exception;
    }
    
    /**
     * Determine whether to use a <code>Thread</code> for execution or not.
     * 
     * @param state If <b>true</b>, then a thread will be used and the task
     * will run asynchronously.
     * Otherwise, if <b>false</b>, then the task will run synchronously.
     */
    public void useThread(boolean state)
    {
    	m_useThread = state;
    }
    
}
